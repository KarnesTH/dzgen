#include "categorizer.h"

#include <QHash>
#include <QMap>
#include <QRegularExpression>

namespace {
    struct Rule {
        QString category;
        QRegularExpression pattern;
    };

    struct RuleGroup {
        QList<Rule> rules;
        QString fallback;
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
            rule("Ghillies", "ghillie"),
            rule("Holsters_And_Pouches", "sheath"),
            rule("Drinks", "bottle|canteen"),
            rule("Electronics", "headphones|radio"),
            rule("Armbands", "patch|armband"),
            rule("Sweaters_And_Hoodies", "hoodie|sweater"),
            rule("Vests", "vest|chestrig|(^|_)armor(_|$)|plate_carrier|jpc"),
            rule("Holsters_And_Pouches", "pouch|holster"),
            rule("Backpacks", "backpack|pack(_|$)|bag|camelback|sling"),
            rule("Helmets", "helmet"),
            rule("Masks", "balaclava|mask|shemagh|gaiter|keffiyeh"),
            rule("Hats_And_Hoods", "hat(_|$)|cap(_|$)|beanie|boonie|beret|(^|_)hood(_|$)"),
            rule("Eyewear", "goggles|glasses|nvg"),
            rule("Gloves", "glove"),
            rule("Boots_And_Shoes", "boot|shoe"),
            rule("Shirts_And_TShirts", "shirt|longsleeve"),
            rule("Pants_And_Shorts", "pants|trousers|shorts|jeans"),
            rule("Coats_And_Jackets", "jacket|coat|parka|smock"),
            rule("Belts", "belt"),
        };
        return rules;
    }

    const QList<Rule> &otherRules() {
        static const QList<Rule> rules{
            rule("Kits", "(^|_)kit(_|$)"),
            rule("Tents", "tent"),
            rule("Knifes", "knife|machete|cleaver|sword|scimitar|akinaka|jambiya"),
            rule("Melee_Weapons", "knuckles|baton|(^|_)bat(_|$)|mace|broom"),
            rule("Locks", "codelock|(^|_)lock(_|$)"),
            rule("Containers", "crate|case|locker|cabinet|rack(_|$)|box|fridge|safe|chest(_|$)|barrel|pot(_|$)|sack"),
            rule("Furnishings", "trash|table|shelf|stand|wagon|palette|storage|gun_wall"),
            rule("Gardening", "planter|greenhouse"),
            rule("Supplies", "plank|brick|mortar|nail|rope|wire|tape"),
        };
        return rules;
    }

    const QList<Rule> &foodRules() {
        static const QList<Rule> rules{
            rule("Drinks", "soda|lassi|ayran|bottle|wine|juice|milk|water"),
        };
        return rules;
    }

    const QList<Rule> &vehicleRules() {
        static const QList<Rule> rules{
            rule("Vehicle_Parts", "(^|_)(doors?|hood|trunk|wheel|shield[a-z]*|bumper|fender)(_|$)"),
            rule("Cars", "motorbike|offroad|hatchback|sedan|truck|landrover|uaz|tractor|(^|_)bus(_|$)|vodnik"),
        };
        return rules;
    }

    const QList<Rule> &allRules() {
        static const QList<Rule> rules = weaponRules() + clothingRules() + otherRules() + foodRules() + vehicleRules();
        return rules;
    }

    RuleGroup groupFor(const QString &typesCategory) {
        const QString group = typesCategory.toLower();
        if (group == u"weapons") {
            return {weaponRules(), "Weapons"};
        }
        if (group == u"clothes") {
            return {clothingRules(), "Clothing"};
        }
        if (group == u"containers") {
            return {clothingRules() + otherRules(), "Containers"};
        }
        if (group == u"tools") {
            return {otherRules(), "Tools"};
        }
        if (group == u"food") {
            return {foodRules(), "Food"};
        }
        if (group == u"lootdispatch" || group == u"vehiclesparts") {
            return {vehicleRules(), "Vehicle_Parts"};
        }
        return {{}, "Other"};
    }

    QString firstMatch(const QList<Rule> &rules, const QString &name) {
        for (const Rule &rule: rules) {
            if (rule.pattern.match(name).hasMatch()) {
                return rule.category;
            }
        }
        return {};
    }
}

QList<ItemCategory> Categorizer::categorize(const QList<TypeEntry> &entries) {
    const QString fallbackCategory = dominantCategory(entries);

    QMap<QString, QList<TypeEntry> > grouped;
    for (const TypeEntry &entry: entries) {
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
    const RuleGroup group = groupFor(typesCategory);

    if (const QString category = firstMatch(group.rules, name); !category.isEmpty()) {
        return category;
    }
    if (const QString category = firstMatch(allRules(), name); !category.isEmpty()) {
        return category;
    }
    return group.fallback;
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

QString Categorizer::displayName(const QString &prefix, const ItemCategory &category) {
    return prefix + " " + QString(category.name).replace('_', ' ');
}

QString Categorizer::normalized(const QString &name) {
    QString out;
    for (const QChar c: name.toLower()) {
        if (c.isLetterOrNumber()) {
            out.append(c);
        }
    }
    return out;
}

QString Categorizer::dominantCategory(const QList<TypeEntry> &entries) {
    QHash<QString, int> counts;
    for (const TypeEntry &entry: entries) {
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
