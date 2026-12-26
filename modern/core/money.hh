#pragma once

// Money as a signed count of cents. Replaces the legacy mix of int cents and
// Flt rates; all arithmetic is integral and rounding is explicit.

#include <compare>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace vt {

class Money {
public:
    constexpr Money() = default;
    static constexpr Money fromCents(std::int64_t cents) { return Money(cents); }

    constexpr std::int64_t cents() const { return cents_; }

    constexpr Money operator+(Money o) const { return Money(cents_ + o.cents_); }
    constexpr Money operator-(Money o) const { return Money(cents_ - o.cents_); }
    constexpr Money operator-() const { return Money(-cents_); }
    constexpr Money operator*(std::int64_t qty) const { return Money(cents_ * qty); }
    constexpr Money &operator+=(Money o) { cents_ += o.cents_; return *this; }
    constexpr Money &operator-=(Money o) { cents_ -= o.cents_; return *this; }

    constexpr auto operator<=>(const Money &) const = default;

    // this * numerator / denominator, rounded half away from zero to the
    // nearest cent (the legacy FltToPrice rule), in exact integer math.
    constexpr Money scaled(std::int64_t numerator, std::int64_t denominator) const
    {
        std::int64_t num = 0;
        if (__builtin_mul_overflow(cents_, numerator, &num)) {
            // Past what 64 bits hold (only an absurd amount: a damaged
            // record): near enough in long double, held to what fits,
            // never undefined.
            const long double v = (long double)cents_ * numerator / denominator;
            constexpr long double top = 9.2e18L;
            return Money(std::int64_t(v > top ? top : v < -top ? -top : v));
        }
        const std::int64_t q = num / denominator;
        const std::int64_t r = num % denominator;
        const std::int64_t twice = (r < 0 ? -r : r) * 2;
        if (twice >= (denominator < 0 ? -denominator : denominator))
            return Money(num < 0 ? q - 1 : q + 1);
        return Money(q);
    }

    // Percentage in basis points (1 bp = 0.01%), e.g. 10% = 1000.
    constexpr Money percent(std::int64_t basisPoints) const { return scaled(basisPoints, 10000); }

    // Rate in parts per million, e.g. 9.975% = 99750. Tax rates use this so
    // three-decimal rates (Quebec QST) are exact.
    constexpr Money ppm(std::int64_t partsPerMillion) const { return scaled(partsPerMillion, 1000000); }

    // "12.34", "-0.05" (stable, machine-readable form for JSON/CSV).
    std::string toString() const
    {
        const std::int64_t a = cents_ < 0 ? -cents_ : cents_;
        std::string frac = std::to_string(a % 100);
        if (frac.size() < 2) frac.insert(0, "0");
        return (cents_ < 0 ? "-" : "") + std::to_string(a / 100) + "." + frac;
    }

    // Human-readable form with explicit separators and visible decimals.
    // `places` 0 is for currencies whose everyday unit has no sub-unit
    // (Colombian or Chilean peso, yen): the value is rounded for display only;
    // toString() and arithmetic stay exact cents.
    std::string format(const std::string &decimalPoint = ".", const std::string &groupSeparator = {},
                       int places = 2) const
    {
        const int shown = places < 0 ? 0 : places > 2 ? 2 : places;
        const std::int64_t placeDigits = shown == 0 ? 1 : shown == 1 ? 10 : 100;
        const std::int64_t divisor = 100 / placeDigits;
        const std::int64_t a = cents_ < 0 ? -cents_ : cents_;
        const std::int64_t units = (a + divisor / 2) / divisor;
        std::string whole = std::to_string(units / placeDigits);
        if (!groupSeparator.empty())
            for (int pos = int(whole.size()) - 3; pos > 0; pos -= 3)
                whole.insert(std::size_t(pos), groupSeparator);
        std::string out = (cents_ < 0 && units != 0 ? "-" : "") + whole;
        if (shown > 0) {
            std::string frac = std::to_string(units % placeDigits);
            while (int(frac.size()) < shown)
                frac.insert(0, "0");
            out += decimalPoint + frac;
        }
        return out;
    }

private:
    constexpr explicit Money(std::int64_t cents) : cents_(cents) {}
    std::int64_t cents_ = 0;
};

inline std::string formatMoney(Money m, const std::string &symbol, const std::string &decimalPoint,
                               const std::string &groupSeparator, int places)
{
    std::string s = m.format(decimalPoint, groupSeparator, places);
    return s.front() == '-' ? "-" + symbol + s.substr(1) : symbol + s;
}

} // namespace vt
