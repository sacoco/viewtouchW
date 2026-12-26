#include <catch2/catch_test_macros.hpp>

#include "app/pos_json.hh"
#include "core/country.hh"
#include "pos_fixture.hh"
#include "qt_catch.hh"

using namespace Qt::StringLiterals;
using namespace vt;
using vt::app::PosService;

namespace {

struct Pos {
    test::RecordingSink sink;
    PosService pos{test::seedPosData(), &sink};

    void login()
    {
        for (const char *p = "1234"; *p; ++p)
            pos.pinKey(QString(QChar(*p)));
        REQUIRE(pos.login());
    }
};

} // namespace

TEST_CASE("Store Settings: switching the country applies the Colombia profile", "[country][admin]")
{
    Pos t;
    t.login();

    QVariantMap store = t.pos.adminRecords(u"store"_s).value(0).toMap();
    CHECK(store.value(u"country"_s).toString() == u"US");
    store[u"country"_s] = QStringLiteral("CO");
    REQUIRE(t.pos.adminSave(u"store"_s, 0, store));

    const core::PosSettings &s = t.pos.shared()->settings;
    CHECK(s.country == "CO");
    CHECK(s.currencyCode == "COP");
    CHECK(s.decimalPlaces == 0);
    CHECK(s.decimalSeparator == ",");
    CHECK(s.thousandsSeparator == ".");
    CHECK(s.language == "es");
    CHECK(s.cardCurrency == "cop");
    CHECK(s.voluntaryGratuity);
    CHECK(s.tax.rulesBased());
    CHECK(t.pos.format(Money::fromCents(1250000)) == u"$12.500"_s);

    // Round-trips through storage, including rules and their default codes.
    const core::PosSettings back = app::settingsFromJson(app::toJson(s));
    CHECK(back.country == "CO");
    CHECK(back.currencyCode == "COP");
    CHECK(back.decimalPlaces == 0);
    CHECK(back.voluntaryGratuity);
    CHECK(back.tax.rulesBased());
    REQUIRE(back.tax.rule("CO_INC8"));
    CHECK(back.tax.rule("CO_INC8")->ratePpm == 80000);
    CHECK(back.tax.rule("CO_INC8")->included);
    CHECK(back.tax.defaultTaxCode.at(core::TaxClass::Food) == "CO_INC8");
    CHECK(back.tax.defaultTaxCode.at(core::TaxClass::Merchandise) == "CO_IVA19");

    // The manager's Taxes screen edits the rule rates, not the legacy fields.
    QVariantMap taxes = t.pos.adminRecords(u"taxes"_s).value(0).toMap();
    CHECK(taxes.value(u"food"_s).toDouble() == 8.0);
    CHECK(taxes.value(u"merchandise"_s).toDouble() == 19.0);
    taxes[u"food"_s] = 10.0;
    REQUIRE(t.pos.adminSave(u"taxes"_s, 0, taxes));
    CHECK(t.pos.shared()->settings.tax.rule("CO_INC8")->ratePpm == 100000);
    CHECK(t.pos.shared()->settings.tax.rule("CO_IVA19")->ratePpm == 190000);

    // Switching back restores the legacy US path and its presentation.
    store = t.pos.adminRecords(u"store"_s).value(0).toMap();
    store[u"country"_s] = QStringLiteral("US");
    REQUIRE(t.pos.adminSave(u"store"_s, 0, store));
    CHECK(t.pos.shared()->settings.country == "US");
    CHECK_FALSE(t.pos.shared()->settings.tax.rulesBased());
    CHECK(t.pos.shared()->settings.currencyCode == "USD");
    CHECK(t.pos.shared()->settings.decimalPlaces == 2);
    CHECK(t.pos.format(Money::fromCents(1250)) == u"$12.50"_s);
}

TEST_CASE("Setup guide: a new store chooses Colombia", "[country][setup]")
{
    app::PosData data = test::seedPosData();
    data.settings.setupDone = false;
    app::PosService pos(std::move(data), nullptr);
    for (const char *p = "1234"; *p; ++p)
        pos.pinKey(QString(QChar(*p)));
    REQUIRE(pos.login());
    REQUIRE(pos.setupStore(u"Restaurante Demo"_s, QString(), u"restaurant"_s, u"CO"_s));
    CHECK(pos.shared()->settings.country == "CO");
    CHECK(pos.shared()->settings.currencyCode == "COP");
    CHECK(pos.shared()->settings.language == "es");
    CHECK(pos.shared()->settings.tax.rulesBased());
    CHECK(pos.shared()->settings.voluntaryGratuity);
    CHECK(pos.setupInfo().value(u"country"_s).toString() == u"CO"_s);
}
