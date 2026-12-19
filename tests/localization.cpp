#include "app/localization.h"
#include <cstring>
#include <iostream>
#include <set>

namespace {
struct Entry { const char *english, *translation; };
const Entry catalog[] = {
#include "app/ru/menu.inc"
#include "app/ru/world.inc"
#include "app/ru/story.inc"
#include "app/ru/local.inc"
#include "app/ru/contracts.inc"
#include "app/ru/remote.inc"
#include "app/ru/tasks.inc"
};

int errors = 0;
void check(const std::string &text, const std::string &expected)
{
    const std::string actual = Localization::Display(text.c_str());
    if (actual != expected) {
        std::cerr << text << "\nExpected: " << expected << "\nGot: " << actual << '\n';
        ++errors;
    }
}

std::string sample(const char *text, std::string &specifiers)
{
    std::string result;
    int n = 0;
    while (*text) {
        if (*text != '%') {
            result += *text++;
            continue;
        }
        const char *code = text + 1 + strspn(text + 1, ".0123456789");
        if (!*code || !strchr("sdfc%", *code)) {
            result += *text++;
            continue;
        }
        specifiers.append(text, code + 1 - text);
        switch (*code) {
            case 's': result += "TestNode" + std::to_string(++n); break;
            case 'd': result += std::to_string(100 + ++n); break;
            case 'c': result += 'B'; break;
            case 'f': result += "1.5"; break;
            case '%': result += '%'; break;
        }
        text = code + 1;
    }
    return result;
}
} // namespace

int main()
{
    using namespace Localization;
    SetRussian(true);
    std::set<std::string> keys;
    for (const Entry &entry : catalog) {
        std::string a, b;
        const std::string source = sample(entry.english, a);
        const std::string translated = sample(entry.translation, b);
        if (!keys.insert(entry.english).second || translated.empty() || a != b) {
            std::cerr << "Duplicate, empty or mismatched entry: " << entry.english << '\n';
            ++errors;
        }
        if (!a.empty()) check(source, translated);
    }
    for (const char *name : {"Uplink Corporation", "Arunmor Corporation", "ARC", "InterNIC",
            "Uplink International Bank", "Global Criminal Database", "File_Copier", "Trace_Tracker",
            "Revelation", "Faith", "10.20.30.40", "alice@example.org"}) check(name, name);
    check("New User", "Новый агент");
    check("Subject : Welcome to Uplink", "Тема: Добро пожаловать в Uplink");
    check("AccNo", "Счёт");
    check("Bank", "Банк");
    check("GRADE 15 UPLINK AGENT\nRating: Beginner", "АГЕНТ Uplink УРОВНЯ 15\nРейтинг: Новичок");
    check("NEUROMANCER (Unofficial)\nRating: Neutral", "NEUROMANCER (неофициальный)\nРейтинг: Нейтральный");
    check("Congratulations Agent Next - you have reached the next Uplink Rating.\n\nYour rating is now Intermediate.",
          "Поздравляем, агент Next. Ваш рейтинг Uplink вырос.\n\nВаш новый рейтинг: Продвинутый.");
    check("'Counter offer from a friend', From 'internal@Arunmor.net'",
          "'Встречное предложение от друга', от 'internal@Arunmor.net'");
    check("RE your email\n'Welcome to ARC'\n\n", "Ответ на Ваше письмо\n'Добро пожаловать в ARC'\n\n");
    check("Subject : Arunmor has been busted", "Тема: Рейд в штаб-квартире ARC");
    check("15:04.02, 5 March 2010", "15:04:02, 5 мар. 2010");
    check("Payment for this job is 3600 credits.\nYou will require 17 GigaQuads of storage space.\n",
          "Оплата: 3600 кр.\nВам понадобится 17 Gq свободного места.\n");
    check("The financial computer system TesoFjord Bank has been penetrated from an unknown source.",
          "В финансовую систему TesoFjord Bank проникли неизвестные.");
    check("Welcome to Uplink\n\nLinks included : \n- Uplink Test Machine\n",
          "Добро пожаловать в Uplink\n\nПриложенные ссылки:\n- Uplink Test Machine\n");
    check("Welcome to Uplink\n\nCodes included : \n[Uplink Test Machine]\n- NAME:'Next', CODE:'Close'\n- CODE:'1234'\n",
          "Добро пожаловать в Uplink\n\nПриложенные коды:\n[Uplink Test Machine]\n- Имя: 'Next', код: 'Close'\n- Код: '1234'\n");
    check("Results of IP Probe\n\nData included : \n10.20.30.40", "Результаты IP_Probe\n\nПриложенные данные:\n10.20.30.40");
    check("Unfortunately, your new gateway does not have enough space to contain all of your old hardware.  "
          "As such, we have been forced to remove the following items from your new system :\n\nMemory ( 8 Gq )\nModem (2 Ghz)",
          "В новом шлюзе не хватило места для всего прежнего оборудования. Мы сняли со шлюза следующие компоненты:\n\n"
          "Память ( 8 Gq )\nМодем (2 Ghz)");
    check("I have completed the following mission:\nUplink Test Machine\nFile server\n\n"
          "Please credit my account with the remaining payment ASAP.\nAdditional requested data:\n",
          "Задание выполнено:\nUplink Test Machine\nФайловый сервер\n\n"
          "Прошу как можно скорее перечислить остаток оплаты на мой счёт.\nДополнительные данные по Вашему запросу:\n");
    if (Glyphs("Ёжик") != L"Ёжик" || Glyphs("caf\xe9") != L"caf\u00e9") ++errors;
    for (size_t i = 0; i <= 8; ++i) {
        const std::wstring prefix = Glyphs(Reveal("New User", i));
        if (std::wstring(L"Новый агент").find(prefix) != 0) ++errors;
    }
    SetRussian(false);
    check("Subject : Arunmor has been busted", "Subject : ARC has been busted");
    check("Arunmor has been busted?", "Arunmor has been busted?");
    check("'Arunmor has been busted', From 'internal@Arunmor.net'", "'ARC has been busted', From 'internal@Arunmor.net'");
    for (const Entry &entry : catalog) check(entry.english, entry.english);
    SetRussian(true);
    check("Auto", "Авто");
    DisableRussian();
    SetRussian(true);
    check("Auto", "Auto");
    std::cout << keys.size() << " entries, " << errors << " errors\n";
    return errors ? 1 : 0;
}
