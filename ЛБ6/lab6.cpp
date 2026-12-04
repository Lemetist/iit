#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

class Hobby {
public:
    Hobby(std::string name, int minutes);
    virtual ~Hobby() = default;

    int duration() const;
    virtual void print(std::ostream& out) const;

private:
    std::string name_;
    int minutes_;
};

class Sport : public Hobby {
public:
    Sport(std::string name, int minutes, int sessions);
    void print(std::ostream& out) const override;

private:
    int sessions_;
};

class Football : public Sport {
public:
    Football(std::string name, int minutes, int sessions, std::string team);
    void print(std::ostream& out) const override;

private:
    std::string team_;
};

class Music : public Hobby {
public:
    Music(std::string name, int minutes, std::string instrument);
    void print(std::ostream& out) const override;

private:
    std::string instrument_;
};

namespace {
std::string checkedText(std::string text, const char* error) {
    if (text.find_first_not_of(" \t\r\n") == std::string::npos) {
        throw std::invalid_argument(error);
    }
    return text;
}

int positive(int value, const char* error) {
    if (value <= 0) {
        throw std::invalid_argument(error);
    }
    return value;
}
}

Hobby::Hobby(std::string name, int minutes)
    : name_(checkedText(std::move(name), "Введите название занятия.")),
      minutes_(positive(minutes, "Длительность должна быть больше нуля.")) {}

int Hobby::duration() const {
    return minutes_;
}

void Hobby::print(std::ostream& out) const {
    out << name_ << ", " << minutes_ << " мин";
}

Sport::Sport(std::string name, int minutes, int sessions)
    : Hobby(std::move(name), minutes),
      sessions_(positive(sessions, "Число тренировок должно быть больше нуля.")) {}

void Sport::print(std::ostream& out) const {
    Hobby::print(out);
    out << ", тренировок в неделю: " << sessions_;
}

Football::Football(std::string name, int minutes, int sessions, std::string team)
    : Sport(std::move(name), minutes, sessions),
      team_(checkedText(std::move(team), "Введите название команды.")) {}

void Football::print(std::ostream& out) const {
    Sport::print(out);
    out << ", команда: " << team_;
}

Music::Music(std::string name, int minutes, std::string instrument)
    : Hobby(std::move(name), minutes),
      instrument_(checkedText(std::move(instrument), "Введите инструмент.")) {}

void Music::print(std::ostream& out) const {
    Hobby::print(out);
    out << ", инструмент: " << instrument_;
}

namespace {
std::string readLine() {
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw std::runtime_error("Ввод закончился раньше времени.");
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

int readInt() {
    std::istringstream input(readLine());
    int value;
    char extra;
    if (!(input >> value) || (input >> extra)) {
        throw std::invalid_argument("Ожидалось целое число в диапазоне int.");
    }
    return value;
}
}

int main() {
    try {
        std::cout << "Спорт (название, минуты, тренировки, по одному в строке)\n";
        Sport sport{readLine(), readInt(), readInt()};

        std::cout << "Футбол (название, минуты, тренировки, команда)\n";
        Football football{readLine(), readInt(), readInt(), readLine()};

        std::cout << "Музыка (название, минуты, инструмент)\n";
        Music music{readLine(), readInt(), readLine()};

        const Hobby* activities[] = {&sport, &football, &music};
        long long total = 0;
        for (const Hobby* activity : activities) {
            activity->print(std::cout);
            std::cout << '\n';
            total += activity->duration();
        }
        std::cout << "Общая длительность: " << total << " мин\n";
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
