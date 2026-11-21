#include "categorizer.h"

#include <QHash>
#include <QMap>
#include <QRegularExpression>

namespace {
struct Rule {
    QString category;
    QRegularExpression pattern;
};

Rule rule(const QString &category, const QString &pattern) {
    return {category, QRegularExpression(pattern, QRegularExpression::CaseInsensitiveOption)};
}

const QList<Rule> &weaponRules() {
    static const QList<Rule> rules{
        rule("Ammo_Boxes", "ammobox"),
        rule("Ammo", "(^|_)ammo(_|$)"),
        rule("Magazines", R"((^|_)mag(_|$)|mag$|magazine|\d+rnd|drum|stanag|cmag)"),
        rule("Muzzles", "suppressor|silencer|compensator|muzzle|brake"),
        rule("Optics", "optic|scope|sight|acog|reddot|holo|pso|kobra"),
        rule("Bayonets", "bayonet"),
        rule("Buttstocks", "bttstck|buttstock|stock"),
        rule("Handguards", "hndgrd|hndguard|handguard"),
        rule("Lights", "light"),
        rule("Attachments", "bipod|(^|_)[av]fg(_|$)|grip|barrel|frame"),
    };
    return rules;
}

const QList<Rule> &clothingRules() {
    static const QList<Rule> rules{
        rule("Holsters_And_Pouches", "sheath"),
        rule("Drinks", "bottle|canteen"),
        rule("Electronics", "headphones|radio"),
        rule("Armbands", "patch|armband"),
        rule("Sweaters_And_Hoodies", "hoodie|sweater"),
        rule("Vests", "vest|chestrig|armor|plate_carrier|jpc"),
        rule("Holsters_And_Pouches", "pouch|holster"),
        rule("Backpacks", "backpack|(^|_)pack(_|$)|bag|camelback|sling"),
        rule("Helmets", "helmet"),
        rule("Masks", "balaclava|mask|shemagh|gaiter"),
        rule("Hats_And_Hoods", "(^|_)(hat|cap|beanie|boonie|hood)(_|$)"),
        rule("Eyewear", "goggles|glasses|nvg"),
        rule("Gloves", "glove"),
        rule("Boots_And_Shoes", "boot|shoe"),
        rule("Pants_And_Shorts", "pants|trousers|shorts|jeans"),
        rule("Coats_And_Jackets", "jacket|coat|parka|smock"),
        rule("Shirts_And_TShirts", "shirt|longsleeve"),
        rule("Belts", "belt"),
        rule("Ghillies", "ghillie"),
    };
    return rules;
}

const QList<Rule> &otherRules() {
    static const QList<Rule> rules{
        rule("Kits", "(^|_)kit(_|$)"),
        rule("Tents", "tent"),
        rule("Containers", "crate|case|locker|cabinet|rack|box|fridge|safe|chest"),
        rule("Furnishings", "trash|table|shelf|stand|wagon|palette|storage|gun_wall"),
        rule("Gardening", "planter|greenhouse"),
    };
    return rules;
}

const QList<Rule> &allRules() {
    static const QList<Rule> rules = weaponRules() + clothingRules() + otherRules();
    return rules;
}
}

QList<ItemCategory> Categorizer::categorize(const QList<TypeEntry> &entries) {
    const QString fallbackCategory = dominantCategory(entries);

    QMap<QString, QList<TypeEntry>> grouped;
    for (const TypeEntry &entry : entries) {
        const QString typesCategory = entry.category.isEmpty() ? fallbackCategory : entry.category;
        grouped[categoryOf(entry.name, typesCategory)].append(entry);
    }

    QList<ItemCategory> categories;
    for (auto it = grouped.cbegin(); it != grouped.cend(); ++it) {
        categories.append({it.key(), templateOf(it.key()), it.value()});
    }
    return categories;
}

QString Categorizer::categoryOf(const QString &name, const QString &typesCategory) {
    const QString group = typesCategory.toLower();

    const QList<Rule> *rules = &allRules();
    QString fallback = "Other";
    if (group == u"weapons") {
        rules = &weaponRules();
        fallback = "Weapons";
    } else if (group == u"clothes" || group == u"containers") {
        rules = &clothingRules();
        fallback = "Clothing";
    } else if (group == u"tools") {
        rules = &otherRules();
    }

    for (const Rule &rule : *rules) {
        if (rule.pattern.match(name).hasMatch()) {
            return rule.category;
        }
    }
    return fallback;
}

QString Categorizer::templateOf(const QString &category) {
    static const QHash<QString, QString> fallbackTemplates{
        {"Weapons", "Assault_Rifles"},
        {"Attachments", "Handguards"},
        {"Clothing", "Shirts_And_TShirts"},
        {"Other", ""},
    };
    return fallbackTemplates.value(category, category);
}

QString Categorizer::dominantCategory(const QList<TypeEntry> &entries) {
    QHash<QString, int> counts;
    for (const TypeEntry &entry : entries) {
        if (!entry.category.isEmpty()) {
            ++counts[entry.category];
        }
    }

    QString dominant;
    int highest = 0;
    for (auto it = counts.cbegin(); it != counts.cend(); ++it) {
        if (it.value() > highest || (it.value() == highest && it.key() < dominant)) {
            dominant = it.key();
            highest = it.value();
        }
    }
    return dominant;
}