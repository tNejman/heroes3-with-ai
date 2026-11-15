#pragma once
#include <concepts>
#include <cstdlib>
#include <format>
#include <iostream>
#include <mutex>
#include <set>
#include <source_location>
#include <string_view>
#include <tuple>
#include <typeinfo>

namespace err {

[[nodiscard]] constexpr std::string_view scope( std::string_view fn ) noexcept {
  if ( auto p = fn.find( '(' ); p != std::string_view::npos ) {
    fn.remove_suffix( fn.size() - p );  // drop "(...)" and trailing qualifiers
  }
  if ( auto s = fn.rfind( ' ' ); s != std::string_view::npos ) {
    fn.remove_prefix( s + 1 );  // drop return type -> "Foo::bar"
  }
  return fn;
}

[[nodiscard]] constexpr std::string_view scopeFunName(
    std::source_location src = std::source_location::current() ) noexcept {
  return scope( src.function_name() );
}

template <class E>
[[noreturn]] void raise( std::string_view text, std::source_location loc = std::source_location::current() ) {
  throw E{ std::format( "{} -> {} -> {}", typeid( E ).name(), scopeFunName( loc ), text ) };
}

template <class E>
[[noreturn]] void raise( std::source_location loc = std::source_location::current() ) {
  throw E{ std::format( "{} -> {}", typeid( E ).name(), scopeFunName( loc ) ) };
}

template <class E, class Forward>
requires( !std::convertible_to<Forward, std::string_view> )
[[noreturn]] void raise( Forward arg, std::source_location loc = std::source_location::current() ) {
  throw E{ std::format( "{} -> {}", typeid( E ).name(), scopeFunName( loc ) ), arg };
}

template <class E, class Forward>
requires( !std::convertible_to<Forward, std::string_view> )
[[noreturn]] void raise( std::string_view text, Forward arg,
                         std::source_location loc = std::source_location::current() ) {
  throw E{ std::format( "{} -> {} -> {}", typeid( E ).name(), scopeFunName( loc ), text ), arg };
}

struct Cond {
  bool value_;
  std::source_location loc_;
  [[nodiscard]] constexpr Cond( bool v, std::source_location l = std::source_location::current() ) noexcept
      : value_( v ), loc_( l ) {
  }
};

[[noreturn]] inline void abort( std::source_location loc = std::source_location::current() ) {
  std::cout << scopeFunName( loc );
  std::abort();
}

template <typename Arg>
[[noreturn]] inline void abort( Arg msg, std::source_location loc = std::source_location::current() ) {
  std::cout << scopeFunName( loc ) << " -> " << msg;
  std::abort();
}

template <typename... Args>
constexpr void passCondOrAbort( Cond c, Args&&... msgs ) {
  if ( !c.value_ ) {
    std::cout << scopeFunName( c.loc_ ) << " -> ";
    ( std::cout << ... << std::forward<Args>( msgs ) ) << '\n';
    std::abort();
  }
}

template <typename E, typename... Args>
constexpr void passCondOrThrow( bool condition, Args&&... args ) {
  if ( !condition ) {
    raise<E>( std::forward<Args>( args )... );
  }
}

struct SingleCallGuard {
 private:
  [[nodiscard]] static bool isFirstCall( const std::source_location& loc ) noexcept {
    using Key = std::tuple<std::string_view, std::string_view, unsigned, unsigned>;
    static std::mutex mutex;
    static std::set<Key> seen;
    const std::lock_guard lock{ mutex };
    return seen.emplace( loc.file_name(), loc.function_name(), loc.line(), loc.column() ).second;
  }

 public:
  SingleCallGuard( std::source_location loc = std::source_location::current() ) {
    err::passCondOrAbort( isFirstCall( loc ), "SingleCallGuard: ", scopeFunName( loc ) );
  }
};

}  // namespace err