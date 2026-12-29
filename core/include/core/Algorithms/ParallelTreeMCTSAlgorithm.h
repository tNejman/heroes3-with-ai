#pragma once
// Wielowątkowy algorytm MCTS ze zrównolegleniem drzewa (Tree Parallelization)
// metodą lokalnych spinlocków na węzłach oraz mechanizmu virtual loss.

#include <atomic>
#include <chrono>
#include <cstddef>
#include <memory>
#include <numbers>
#include <thread>
#include <utility>
#include <vector>

#if defined( _MSC_VER ) && ( defined( _M_X64 ) || defined( _M_IX86 ) )
#include <immintrin.h>
#endif

#include "core/Algorithms/MCTSAlgorithm.h"
#include "core/Game/StateBattle.h"
#include "core/Game/UserCommand.h"

class Battle;

class ParallelTreeMCTSAlgorithm : public virtual MCTSAlgorithm {
 public:
  // Każdy wątek przechodzący przez węzeł dodaje 1 wirtualną wizytę oraz 0.0 do sumy wyników
  // (odpowiednik wyniku -1 w skali [-1, +1] po przeskalowaniu do zakresu [0, 1]).
  static constexpr int VIRTUAL_LOSS_VISITS = 1;

  // Lekki spinlock typu TTAS (test-and-test-and-set) z okresowym yield(),
  // ograniczającym zużycie CPU przy liczbie wątków większej niż liczba rdzeni.
  // Nazwy lock/try_lock/unlock spełniają wymagania konceptu Lockable (std::lock_guard).
  class Spinlock {
   private:
    std::atomic_flag flag_;

    static void cpuRelax() noexcept {
#if defined( _MSC_VER ) && ( defined( _M_X64 ) || defined( _M_IX86 ) )
      _mm_pause();
#elif ( defined( __GNUC__ ) || defined( __clang__ ) ) && ( defined( __x86_64__ ) || defined( __i386__ ) )
      __builtin_ia32_pause();
#elif ( defined( __GNUC__ ) || defined( __clang__ ) ) && ( defined( __aarch64__ ) || defined( __arm__ ) )
      __asm__ __volatile__( "yield" ::: "memory" );
#else
      std::this_thread::yield();
#endif
    }

   public:
    Spinlock() noexcept = default;
    Spinlock( const Spinlock& ) = delete;
    Spinlock& operator=( const Spinlock& ) = delete;
    Spinlock( Spinlock&& ) = delete;
    Spinlock& operator=( Spinlock&& ) = delete;
    ~Spinlock() noexcept = default;

    void lock() noexcept {
      constexpr int YIELD_THRESHOLD = 64;
      int spins = 0;
      while ( true ) {
        if ( !flag_.test_and_set( std::memory_order_acquire ) ) {
          return;
        }
        while ( flag_.test( std::memory_order_relaxed ) ) {
          if ( ++spins >= YIELD_THRESHOLD ) {
            std::this_thread::yield();
            spins = 0;
          } else {
            cpuRelax();
          }
        }
      }
    }

    [[nodiscard]] bool try_lock() noexcept {
      return !flag_.test( std::memory_order_relaxed ) && !flag_.test_and_set( std::memory_order_acquire );
    }

    void unlock() noexcept {
      flag_.clear( std::memory_order_release );
    }
  };

  // Węzeł współdzielonego drzewa MCTS zabezpieczony lokalnym spinlockiem.
  // Dzieci przechowywane są przez std::unique_ptr, co gwarantuje stabilność wskaźników
  // (parent_ oraz węzłów trzymanych przez inne wątki) przez cały czas trwania wyszukiwania.
  class ParallelMCTSNode {
   private:
    mutable Spinlock mutex_;
    ParallelMCTSNode* const parent_ = nullptr;
    const bool moved_by_attacker_ = true;
    const UserCommand move_;

    bool is_terminal_ = false;
    int visits_ = 0;          // Rzeczywiste, zakończone symulacje.
    int virtual_visits_ = 0;  // Aktywne symulacje w toku (virtual loss: +1 wizyta, +0.0 wynik).
    double score_ = 0.0;      // Suma rzeczywistych wyników w [0.0, 1.0] z perspektywy strony wykonującej ruch.

    std::vector<std::unique_ptr<ParallelMCTSNode>> children_;

    // Wymaga założonego mutex_ na bieżącym węźle.
    [[nodiscard]] double uctValueUnlocked( int parent_effective_visits, double cp_constant ) const noexcept;

    // Wymaga założonego mutex_ na bieżącym węźle (rodzicu).
    // Hierarchia blokowania jest zawsze jednokierunkowa: rodzic -> pojedyncze dziecko.
    [[nodiscard]] ParallelMCTSNode* selectBestChildAndApplyVirtualLossUnlocked( double cp_constant ) noexcept;

    // Wymaga założonego mutex_ na bieżącym węźle.
    void setMovesUnlocked( std::vector<UserCommand>&& moves, bool moved_by_attacker );

   public:
    ParallelMCTSNode( ParallelMCTSNode* parent, UserCommand move, bool moved_by_attacker ) noexcept;
    ParallelMCTSNode( const ParallelMCTSNode& ) = delete;
    ParallelMCTSNode& operator=( const ParallelMCTSNode& ) = delete;
    ParallelMCTSNode( ParallelMCTSNode&& ) = delete;
    ParallelMCTSNode& operator=( ParallelMCTSNode&& ) = delete;
    ~ParallelMCTSNode() = default;

    [[nodiscard]] const std::vector<std::unique_ptr<ParallelMCTSNode>>& getChildren() const noexcept;
    [[nodiscard]] UserCommand getMove() const noexcept;
    [[nodiscard]] int getVisits() const noexcept;
    [[nodiscard]] int getVirtualVisits() const noexcept;
    [[nodiscard]] double getScore() const noexcept;

    // Wywoływać po zakończeniu pracy wszystkich wątków (wybór dziecka o najwyższej średniej).
    [[nodiscard]] ParallelMCTSNode& getBestChild() noexcept;

    void setMoves( std::vector<UserCommand>&& moves, bool moved_by_attacker );

    // Złączone fazy Selection i Expansion z lokalnym blokowaniem węzłów oraz nakładaniem virtual loss.
    // Zwraca parę {węzeł_docelowy, czy_stan_terminalny}. Każdy węzeł na ścieżce od korzenia
    // (włącznie z korzeniem i węzłem docelowym) ma nałożony dokładnie jeden virtual loss.
    [[nodiscard]] std::pair<ParallelMCTSNode*, bool> selectAndExpand( game::StateBattle& sim_state,
                                                                      double cp_constant );

    // Faza Backpropagation: blokuje wyłącznie jeden węzeł naraz idąc ku korzeniowi,
    // zdejmuje virtual loss i dopisuje rzeczywistą wizytę oraz wynik w zakresie [0, 1].
    void backPropagate( double value ) noexcept;

    // Wywoływać po dołączeniu (join) wszystkich wątków roboczych.
    void printSearchStats( std::chrono::steady_clock::duration elapsed, const ParallelMCTSNode& best_child,
                           std::size_t thread_count, double cp_constant ) const;
  };

 private:
  std::size_t thread_count_;
  double cp_constant_;

  // Pętla robocza pojedynczego wątku: każdy wątek tworzy własną kopię Battle.
  // Metoda wywołuje wirtualne rollout() z klasy bazowej (lub pochodnej) poza wszelkimi blokadami.
  void runWorker( ParallelMCTSNode& root, Battle& base_battle, Spinlock& copy_lock,
                  std::chrono::steady_clock::time_point deadline, double initial_attacker_strength,
                  double initial_defender_strength );

 public:
  ParallelTreeMCTSAlgorithm() = delete;
  ParallelTreeMCTSAlgorithm( std::chrono::milliseconds time_limit, bool moved_by_attacker,
                             std::size_t thread_count = std::thread::hardware_concurrency(),
                             double cp_constant = std::numbers::sqrt2 ) noexcept;

  ParallelTreeMCTSAlgorithm& operator=( const ParallelTreeMCTSAlgorithm& ) = delete;
  ParallelTreeMCTSAlgorithm& operator=( ParallelTreeMCTSAlgorithm&& ) = delete;

  [[nodiscard]] UserCommand getBestMove( game::StateBattle& state_battle ) override;
  [[nodiscard]] std::size_t getThreadCount() const noexcept;
  [[nodiscard]] double getCpConstant() const noexcept;
};