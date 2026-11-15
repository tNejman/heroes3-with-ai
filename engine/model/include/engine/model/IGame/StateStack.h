#pragma once

#include <memory>
#include <vector>

namespace game {

namespace state {

class IState;

}  // namespace state

class StateStack {
 private:
  std::vector<std::unique_ptr<state::IState>> buf_;

 public:
  [[nodiscard]] StateStack() noexcept;

  [[nodiscard]] const state::IState& nth( int i ) const noexcept;
  [[nodiscard]] state::IState& nth( int i ) noexcept;

  [[nodiscard]] const state::IState& top() const noexcept;
  [[nodiscard]] state::IState& top() noexcept;

  void push( std::unique_ptr<state::IState> ) noexcept;
  void pop() noexcept;

  [[nodiscard]] bool empty() const noexcept;
};

}  // namespace game