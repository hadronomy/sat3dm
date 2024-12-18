#include "reduce/layout.h"

#include <cstdint>
#include <utility>

#include "dm/instance.h"
#include "sat/formula.h"

namespace reduce {

Layout::Layout(std::uint32_t n, std::uint32_t m)
    : u(m),
      not_u(m),
      a(m),
      b(m),
      s1(n * m),
      s2(n * m),
      g1(n * m + m),
      g2(n * m + m),
      n_(n),
      m_(m) {}

std::uint32_t Layout::GarbagePairs() const {
  return n_ == 0 ? 0 : m_ * (n_ - 1);
}

dm::W Layout::TipOf(sat::Literal literal, std::uint32_t j) const {
  const std::uint32_t i = std::to_underlying(literal.variable());
  return literal.negated() ? not_u[i, j] : u[i, j];
}

std::uint32_t Layout::Next(std::uint32_t j) const { return (j + 1) % m_; }

Tip Layout::Role(dm::W w) const {
  const std::uint32_t index = std::to_underlying(w);
  const std::uint32_t cell = index / 2;
  return {.i = cell / m_, .j = cell % m_, .negated = index % 2 == 1};
}

CoreRole Layout::Role(dm::X x) const {
  return CoreRoleOf(std::to_underlying(x));
}

CoreRole Layout::Role(dm::Y y) const {
  return CoreRoleOf(std::to_underlying(y));
}

CoreRole Layout::CoreRoleOf(std::uint32_t index) const {
  const std::uint32_t cells = n_ * m_;
  if (index < cells) return Core{.i = index / m_, .j = index % m_};
  if (index < cells + m_) return ClausePart{.j = index - cells};
  return GarbagePart{.k = index - cells - m_};
}

}  // namespace reduce
