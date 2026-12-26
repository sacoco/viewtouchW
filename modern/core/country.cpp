#include "core/country.hh"

#include "core/settings.hh"

namespace vt::core {

const std::vector<CountryProfile> &countryProfiles()
{
    static const std::vector<CountryProfile> profiles = {
        [] {
            CountryProfile p;
            p.code = "US";
            p.name = "United States";
            p.currencyCode = "USD";
            p.currencySymbol = "$";
            p.decimalSeparator = ".";
            p.thousandsSeparator = "";
            p.decimalPlaces = 2;
            p.defaultLanguage = "en";
            p.cardCurrency = "usd";
            p.defaultCashRoundingCents = 0;
            p.defaultGratuityBp = 0;
            p.defaultGratuityMinGuests = 6;
            p.voluntaryGratuity = false;
            p.defaultTipPercents = {15, 18, 20, 25};
            return p;
        }(),
        [] {
            CountryProfile p;
            p.code = "CO";
            p.name = "Colombia";
            p.currencyCode = "COP";
            p.currencySymbol = "$";
            p.decimalSeparator = ",";
            p.thousandsSeparator = ".";
            p.decimalPlaces = 0;
            p.defaultLanguage = "es";
            p.cardCurrency = "cop";
            p.defaultCashRoundingCents = 0;
            // Restaurant consumption: INC 8 % on the total, included in the
            // menu price. Packaged/merchandise defaults to IVA 19 %; IVA 5 %
            // is available by tax code on an item when needed. Voluntary tip
            // is suggested (10 %) and never enters the tax base.
            p.taxRules = {
                {"CO_INC8", "INC 8%", "inc", 80000, true},
                {"CO_IVA19", "IVA 19%", "iva", 190000, true},
                {"CO_IVA5", "IVA 5%", "iva", 50000, true},
                {"CO_EXEMPT", "Exempt", "exempt", 0, false},
            };
            p.defaultTaxCode = {{TaxClass::Food, "CO_INC8"},
                                {TaxClass::Alcohol, "CO_INC8"},
                                {TaxClass::Merchandise, "CO_IVA19"},
                                {TaxClass::Room, ""}};
            p.defaultGratuityBp = 1000;
            p.defaultGratuityMinGuests = 1;
            p.voluntaryGratuity = true;
            p.defaultTipPercents = {10};
            return p;
        }(),
    };
    return profiles;
}

const CountryProfile *countryProfileFor(const std::string &code)
{
    for (const CountryProfile &p : countryProfiles())
        if (p.code == code)
            return &p;
    return nullptr;
}

void applyCountryProfile(PosSettings &s, const std::string &code)
{
    const CountryProfile *p = countryProfileFor(code);
    if (!p)
        return;
    s.country = p->code;
    // Keep the legacy four rates useful to old reports/ready checks when a
    // rules-based profile is active, while the rules remain the source of truth.
    const auto rulePpm = [&](const std::string &id) {
        const TaxRule *r = nullptr;
        for (const TaxRule &x : p->taxRules)
            if (x.id == id)
                r = &x;
        return r ? r->ratePpm : 0;
    };
    s.currencyCode = p->currencyCode;
    s.currencySymbol = p->currencySymbol;
    s.decimalSeparator = p->decimalSeparator;
    s.thousandsSeparator = p->thousandsSeparator;
    s.decimalPlaces = p->decimalPlaces;
    s.language = p->defaultLanguage;
    s.cardCurrency = p->cardCurrency;
    s.tax.rules = p->taxRules;
    s.tax.defaultTaxCode = p->defaultTaxCode;
    s.tax.foodPpm = rulePpm("CO_INC8");
    s.tax.alcoholPpm = rulePpm("CO_INC8");
    s.tax.merchandisePpm = rulePpm("CO_IVA19");
    s.tax.roomPpm = 0;
    s.tax.taxTakeoutFood = true;
    s.tax.taxGratuity = false;
    s.tax.cashRoundingCents = p->defaultCashRoundingCents;
    s.gratuityBp = p->defaultGratuityBp;
    s.gratuityMinGuests = p->defaultGratuityMinGuests;
    s.voluntaryGratuity = p->voluntaryGratuity;
    s.tipPercents = p->defaultTipPercents;
}

} // namespace vt::core
