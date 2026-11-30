#include "../common/input.hpp"

#include <array>
#include <cmath>
#include <compare>
#include <concepts>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

template <typename T>
concept Numeric = std::integral<T> || std::floating_point<T>;

template <Numeric T>
T clampValue(T value, T minimum, T maximum) {
    if (!(minimum <= maximum)) {
        throw std::invalid_argument("Некорректные границы диапазона");
    }
    if (value < minimum) {
        return minimum;
    }
    if (value > maximum) {
        return maximum;
    }
    return value;
}

template <Numeric T>
auto compareValues(T first, T second) {
    return first <=> second;
}

template <typename T>
void printTraits(const char* name) {
    std::cout << std::boolalpha << name
              << ": числовой=" << Numeric<T>
              << ", указатель=" << std::is_pointer_v<T>
              << ", ссылка=" << std::is_reference_v<T>
              << ", константный=" << std::is_const_v<T> << '\n';
}

class Character {
public:
    Character(std::string name, long double health, long double maxHealth, long double power)
        : name_(std::move(name)), health_(health), maxHealth_(maxHealth), power_(power) {
        if (name_.empty() || !std::isfinite(maxHealth_) || maxHealth_ <= 0
            || !std::isfinite(health_) || health_ < 0 || health_ > maxHealth_
            || !validAmount(power_)) {
            throw std::invalid_argument("Некорректные параметры персонажа");
        }
    }

    static bool validAmount(long double amount) {
        return std::isfinite(amount) && amount >= 0;
    }

    void takeDamage(long double amount) {
        checkAmount(amount);
        health_ = clampValue(health_ - amount, 0.0L, maxHealth_);
    }

    void receiveHealing(long double amount) {
        checkAmount(amount);
        health_ = amount >= maxHealth_ - health_ ? maxHealth_ : health_ + amount;
    }

    const std::string& name() const {
        return name_;
    }

    long double health() const {
        return health_;
    }

    long double attackPower() const {
        return power_;
    }

    void print() const {
        std::cout << name_ << " | здоровье " << health_ << '/' << maxHealth_
                  << " | сила атаки " << power_ << '\n';
    }

private:
    std::string name_;
    long double health_;
    long double maxHealth_;
    long double power_;

    static void checkAmount(long double amount) {
        if (!validAmount(amount)) {
            throw std::invalid_argument("Ожидается конечная неотрицательная величина");
        }
    }
};

template <typename T>
concept Damageable = requires(T& target, long double amount) {
    { target.takeDamage(amount) } -> std::same_as<void>;
};

template <Damageable T, Numeric Amount>
void applyDamage(T& target, Amount amount) {
    target.takeDamage(amount);
}

template <Numeric Amount>
void heal(Character& target, Amount amount) {
    target.receiveHealing(amount);
}

template <Damageable Attacker, Damageable Target>
requires requires(const Attacker& attacker) {
    { attacker.attackPower() } -> Numeric;
}
void attack(const Attacker& attacker, Target& target) {
    applyDamage(target, attacker.attackPower());
}

template <typename T, std::size_t N>
class History {
    static_assert(N > 0);

public:
    void add(const T& value) {
        values_[(start_ + size_) % N] = value;
        if (size_ == N) {
            start_ = (start_ + 1) % N;
        } else {
            ++size_;
        }
    }

    bool empty() const {
        return size_ == 0;
    }

    template <typename Visitor>
    void forEach(Visitor visitor) const {
        for (std::size_t offset = 0; offset < size_; ++offset) {
            visitor(values_[(start_ + offset) % N]);
        }
    }

private:
    T values_[N]{};
    std::size_t start_{};
    std::size_t size_{};
};

struct HealthChange {
    const char* action;
    std::size_t target;
    long double before;
    long double after;
};

using Characters = std::array<Character, 3>;
using HealthHistory = History<HealthChange, 10>;

Characters makeCharacters() {
    return {Character("Рыцарь", 100, 100, 25),
            Character("Маг", 65, 80, 32.5),
            Character("Следопыт", 90, 90, 18)};
}

void printCharacters(const Characters& characters) {
    for (std::size_t index = 0; index < characters.size(); ++index) {
        std::cout << index + 1 << ". ";
        characters[index].print();
    }
}

bool readCharacter(const char* prompt, const Characters& characters, std::size_t& index) {
    int number{};
    while (readNumber(prompt, number)) {
        if (number > 0 && static_cast<std::size_t>(number) <= characters.size()) {
            index = static_cast<std::size_t>(number - 1);
            return true;
        }
        std::cout << "Нет персонажа с таким номером.\n";
    }
    return false;
}

bool readAmount(const char* prompt, long double& amount) {
    while (readNumber(prompt, amount)) {
        if (Character::validAmount(amount)) {
            return true;
        }
        std::cout << "Введите конечное неотрицательное число.\n";
    }
    return false;
}

void recordChange(HealthHistory& history, const Characters& characters, const char* action,
                  std::size_t target, long double before) {
    const auto& character = characters[target];
    if (before != character.health()) {
        history.add({action, target, before, character.health()});
    } else {
        std::cout << "Здоровье не изменилось.\n";
    }
    character.print();
}

void printHistory(const HealthHistory& history, const Characters& characters) {
    if (history.empty()) {
        std::cout << "История пуста.\n";
    }
    history.forEach([&characters](const HealthChange& change) {
        std::cout << change.action << " | " << characters[change.target].name() << ": "
                  << change.before << " -> " << change.after << '\n';
    });
}

void demonstrateTemplates() {
    auto characters = makeCharacters();
    auto& knight = characters[0];
    auto& mage = characters[1];

    std::cout << "clampValue(120, 0, 100) = " << clampValue(120, 0, 100) << '\n'
              << "clampValue(-2.5, 0.0, 80.0) = " << clampValue(-2.5, 0.0, 80.0) << '\n';
    const auto powerOrder = compareValues(knight.attackPower(), mage.attackPower());
    std::cout << "Сила атаки: " << knight.name() << (powerOrder < 0 ? " < " : powerOrder > 0 ? " > " : " = ")
              << mage.name() << '\n';

    std::cout << "Целый урон 130 и вещественный урон 2.5:\n";
    applyDamage(knight, 130);
    applyDamage(mage, 2.5);
    knight.print();
    mage.print();

    std::cout << "Вещественное лечение 110.5 и целое лечение 25:\n";
    heal(knight, 110.5);
    heal(mage, 25);
    knight.print();
    mage.print();

    printTraits<int>("int");
    printTraits<double>("double");
    printTraits<int*>("int*");
    printTraits<int&>("int&");
    printTraits<const int>("const int");
}

int main() {
    auto characters = makeCharacters();
    HealthHistory history;
    while (true) {
        std::cout << "\n1. Персонажи  2. Атака  3. Урон  4. Лечение\n"
                     "5. История  6. Демонстрация шаблонов  0. Выйти\n";
        int command{};
        if (!readNumber("Команда: ", command) || command == 0) {
            break;
        }
        switch (command) {
            case 1: printCharacters(characters); continue;
            case 5: printHistory(history, characters); continue;
            case 6: demonstrateTemplates(); continue;
        }
        if (command < 2 || command > 4) {
            std::cout << "Нет такой команды.\n";
            continue;
        }

        printCharacters(characters);
        std::size_t attacker{};
        if (command == 2 && !readCharacter("Атакующий: ", characters, attacker)) {
            break;
        }
        std::size_t target{};
        if (!readCharacter("Цель: ", characters, target)) {
            break;
        }

        auto& character = characters[target];
        const auto before = character.health();
        if (command == 2) {
            attack(characters[attacker], character);
            recordChange(history, characters, "Атака", target, before);
            continue;
        }
        long double amount{};
        if (!readAmount(command == 3 ? "Величина урона: " : "Величина лечения: ", amount)) {
            break;
        }
        if (command == 3) {
            applyDamage(character, amount);
            recordChange(history, characters, "Урон", target, before);
        } else {
            heal(character, amount);
            recordChange(history, characters, "Лечение", target, before);
        }
    }
}
