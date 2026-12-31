#pragma once

#include <array>
#include <cstddef>
#include <iterator>
#include <span>
#include <utility>

#include "engine/model/IGame/Coords.h"

template <typename TypeInMatrix, size_t Width, size_t Height>
class Matrix {
 private:
  std::array<TypeInMatrix, Width * Height> data_{};

  template <typename Element>
  class ColumnIterator {
   private:
    Element* column_ = nullptr;

   public:
    using iterator_concept = std::forward_iterator_tag;
    using iterator_category = std::input_iterator_tag;
    using value_type = std::span<Element, Height>;
    using difference_type = std::ptrdiff_t;

    [[nodiscard]] constexpr ColumnIterator() noexcept = default;
    [[nodiscard]] explicit constexpr ColumnIterator( Element* column ) noexcept;

    [[nodiscard]] constexpr value_type operator*() const noexcept;
    constexpr ColumnIterator& operator++() noexcept;
    constexpr ColumnIterator operator++( int ) noexcept;
    [[nodiscard]] constexpr bool operator==( const ColumnIterator& ) const noexcept = default;
  };

 public:
  [[nodiscard]] constexpr Matrix() noexcept;
  [[nodiscard]] constexpr Matrix( std::array<std::array<TypeInMatrix, Height>, Width> data ) noexcept;

  [[nodiscard]] constexpr const TypeInMatrix& operator[]( size_t x, size_t y ) const noexcept;
  [[nodiscard]] constexpr TypeInMatrix& operator[]( size_t x, size_t y ) noexcept;
  [[nodiscard]] constexpr const TypeInMatrix& operator[]( CoordPair coords ) const noexcept;
  [[nodiscard]] constexpr TypeInMatrix& operator[]( CoordPair coords ) noexcept;
  [[nodiscard]] constexpr std::span<const TypeInMatrix, Height> operator[]( size_t x ) const noexcept;
  [[nodiscard]] constexpr std::span<TypeInMatrix, Height> operator[]( size_t x ) noexcept;
  [[nodiscard]] constexpr auto begin() const noexcept;
  [[nodiscard]] constexpr auto begin() noexcept;
  [[nodiscard]] constexpr auto end() const noexcept;
  [[nodiscard]] constexpr auto end() noexcept;
};

/* ==== @IMPL ColumnIterator*/

template <typename TypeInMatrix, size_t Width, size_t Height>
template <typename Element>
[[nodiscard]] constexpr Matrix<TypeInMatrix, Width, Height>::ColumnIterator<Element>::ColumnIterator(
    Element* column ) noexcept
    : column_( column ) {
}

template <typename TypeInMatrix, size_t Width, size_t Height>
template <typename Element>
[[nodiscard]] constexpr Matrix<TypeInMatrix, Width, Height>::ColumnIterator<Element>::value_type
Matrix<TypeInMatrix, Width, Height>::ColumnIterator<Element>::operator*() const noexcept {
  return value_type{ column_, Height };
}

template <typename TypeInMatrix, size_t Width, size_t Height>
template <typename Element>
constexpr Matrix<TypeInMatrix, Width, Height>::ColumnIterator<Element>&
Matrix<TypeInMatrix, Width, Height>::ColumnIterator<Element>::operator++() noexcept {
  column_ += Height;
  return *this;
}

template <typename TypeInMatrix, size_t Width, size_t Height>
template <typename Element>
constexpr Matrix<TypeInMatrix, Width, Height>::ColumnIterator<Element>
Matrix<TypeInMatrix, Width, Height>::ColumnIterator<Element>::operator++( int ) noexcept {
  auto previous = *this;
  ++*this;
  return previous;
}

/* ==== @IMPL Matrix ==== */

template <typename TypeInMatrix, size_t Width, size_t Height>
[[nodiscard]] constexpr Matrix<TypeInMatrix, Width, Height>::Matrix() noexcept = default;

template <typename TypeInMatrix, size_t Width, size_t Height>
[[nodiscard]] constexpr Matrix<TypeInMatrix, Width, Height>::Matrix(
    std::array<std::array<TypeInMatrix, Height>, Width> data ) noexcept {
  size_t id = 0;
  for ( auto& column : data ) {
    for ( auto& pos : column ) {
      data_[id++] = std::move( pos );
    }
  }
}

template <typename TypeInMatrix, size_t Width, size_t Height>
[[nodiscard]] constexpr const TypeInMatrix& Matrix<TypeInMatrix, Width, Height>::operator[]( size_t x,
                                                                                             size_t y ) const noexcept {
  return data_[( x * Height ) + y];
}

template <typename TypeInMatrix, size_t Width, size_t Height>
[[nodiscard]] constexpr TypeInMatrix& Matrix<TypeInMatrix, Width, Height>::operator[]( size_t x, size_t y ) noexcept {
  return const_cast<TypeInMatrix&>( std::as_const( *this )[x, y] );
}

template <typename TypeInMatrix, size_t Width, size_t Height>
[[nodiscard]] constexpr const TypeInMatrix& Matrix<TypeInMatrix, Width, Height>::operator[](
    CoordPair coords ) const noexcept {
  return ( *this )[coords.xAsId(), coords.yAsId()];
}

template <typename TypeInMatrix, size_t Width, size_t Height>
[[nodiscard]] constexpr TypeInMatrix& Matrix<TypeInMatrix, Width, Height>::operator[]( CoordPair coords ) noexcept {
  return const_cast<TypeInMatrix&>( std::as_const( *this )[coords] );
}

template <typename TypeInMatrix, size_t Width, size_t Height>
[[nodiscard]] constexpr std::span<const TypeInMatrix, Height> Matrix<TypeInMatrix, Width, Height>::operator[](
    size_t x ) const noexcept {
  return std::span<const TypeInMatrix, Height>{ data_.data() + ( x * Height ), Height };
}

template <typename TypeInMatrix, size_t Width, size_t Height>
[[nodiscard]] constexpr std::span<TypeInMatrix, Height> Matrix<TypeInMatrix, Width, Height>::operator[](
    size_t x ) noexcept {
  return std::span<TypeInMatrix, Height>{ data_.data() + ( x * Height ), Height };
}

template <typename TypeInMatrix, size_t Width, size_t Height>
[[nodiscard]] constexpr auto Matrix<TypeInMatrix, Width, Height>::begin() const noexcept {
  return ColumnIterator<const TypeInMatrix>{ data_.data() };
}

template <typename TypeInMatrix, size_t Width, size_t Height>
[[nodiscard]] constexpr auto Matrix<TypeInMatrix, Width, Height>::begin() noexcept {
  return ColumnIterator<TypeInMatrix>{ data_.data() };
}

template <typename TypeInMatrix, size_t Width, size_t Height>
[[nodiscard]] constexpr auto Matrix<TypeInMatrix, Width, Height>::end() const noexcept {
  return ColumnIterator<const TypeInMatrix>{ data_.data() + data_.size() };
}

template <typename TypeInMatrix, size_t Width, size_t Height>
[[nodiscard]] constexpr auto Matrix<TypeInMatrix, Width, Height>::end() noexcept {
  return ColumnIterator<TypeInMatrix>{ data_.data() + data_.size() };
}