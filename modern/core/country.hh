#pragma once

#include "core/tax.hh"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace vt::core {

struct PosSettings;

// A country preset: currency presentation, default tax rules and tip policy.
// Behavior stays generic; country-specific code only adapts these values and
// external rules (US tax lookup, later DIAN).
struct CountryProfile {
    std::string code;       // ISO 3166-1 alpha-2: "US", "CO"
    std::string name;
    std::string currencyCode;
    std::string currencySymbol;
    std::string decimalSeparator = ".";
    std::string thousandsSeparator;
    int decimalPlaces = 2;
    std::string defaultLanguage = "en";
    std::string cardCurrency = "usd";
    int defaultCashRoundingCents = 0;
    std::vector<TaxRule> taxRules;
    std::map<TaxClass, std::string> defaultTaxCode;
    std::int64_t defaultGratuityBp = 0;
    int defaultGratuityMinGuests = 6;
    bool voluntaryGratuity = false;
    std::vector<int> defaultTipPercents{15, 18, 20, 25};
};

const std::vector<CountryProfile> &countryProfiles();
const CountryProfile *countryProfileFor(const std::string &code);

// Apply a country's preset to the store settings (currency, tax rules, tips,
// card currency, default language). Existing checks keep their closedRates.
void applyCountryProfile(PosSettings &s, const std::string &code);

} // namespace vt::core
