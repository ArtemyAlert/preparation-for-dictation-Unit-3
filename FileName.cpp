#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cwctype>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include <windows.h>

namespace Color {
    constexpr const wchar_t* Reset = L"\033[0m";
    constexpr const wchar_t* Yellow = L"\033[93m"; // Слово для угадывания
    constexpr const wchar_t* Cyan = L"\033[96m"; // Подсказка "слово - перевод" при ошибке
}

struct VocabEntry {
    std::vector<std::wstring> en;
    std::vector<std::wstring> ru;
    std::wstring ru_display;
};

void enableAnsiColors() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode)) {
            SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
}

std::wstring toLowerW(const std::wstring& s) {
    std::wstring res = s;
    for (wchar_t& ch : res) {
        ch = std::towlower(ch);
    }
    return res;
}

std::wstring normalizeSpacesW(const std::wstring& s) {
    std::wstring out;
    bool prevSpace = false;
    for (wchar_t ch : s) {
        if (std::iswspace(ch)) {
            if (!out.empty() && !prevSpace) {
                out.push_back(L' ');
                prevSpace = true;
            }
        }
        else {
            out.push_back(ch);
            prevSpace = false;
        }
    }
    if (!out.empty() && out.back() == L' ') {
        out.pop_back();
    }
    return out;
}

std::wstring cleanInputW(const std::wstring& s) {
    return toLowerW(normalizeSpacesW(s));
}

std::wstring pointsWordW(int score) {
    int absScore = std::abs(score);
    int lastTwo = absScore % 100;
    int lastOne = absScore % 10;

    if (lastTwo >= 11 && lastTwo <= 14) {
        return L"баллов";
    }
    if (lastOne == 1) {
        return L"балл";
    }
    if (lastOne >= 2 && lastOne <= 4) {
        return L"балла";
    }
    return L"баллов";
}

void printMistakesSummary(const std::vector<VocabEntry>& vocab, const std::vector<bool>& hadMistake) {
    std::wcout << L"\nСлова, в которых вы ошиблись:\n";
    bool anyMistake = false;
    for (std::size_t i = 0; i < vocab.size(); ++i) {
        if (hadMistake[i]) {
            anyMistake = true;
            std::wcout << L" - " << Color::Cyan << vocab[i].en[0] << L" - " << vocab[i].ru[0] << Color::Reset << L"\n";
        }
    }
    if (!anyMistake) {
        std::wcout << L" - Ни одной ошибки! Молодец!\n";
    }
}

int main() {
    _setmode(_fileno(stdin), _O_U16TEXT);
    _setmode(_fileno(stdout), _O_U16TEXT);
    enableAnsiColors();

    const std::vector<VocabEntry> vocab = {
        // --- Изображение 1 ---
        {{L"ability"}, {L"способность", L"умение"}, L"способность"},
        {{L"accurate"}, {L"точный", L"аккуратный"}, L"точный"},
        {{L"age"}, {L"возраст", L"эпоха", L"век"}, L"возраст"},
        {{L"be satisfied with"}, {L"быть довольным чем-либо", L"быть довольным"}, L"быть довольным чем-либо"},
        {{L"blow"}, {L"удар", L"дуновение", L"дуть"}, L"удар"},
        {{L"brain"}, {L"мозг"}, L"мозг"},
        {{L"come up with"}, {L"придумать", L"выдвинуть"}, L"придумать"},
        {{L"contribution"}, {L"вклад", L"содействие"}, L"вклад"},
        {{L"decade"}, {L"десятилетие"}, L"десятилетие"},
        {{L"distance"}, {L"расстояние", L"дистанция"}, L"расстояние"},
        {{L"fiction"}, {L"вымысел", L"художественная литература", L"фантастика"}, L"вымысел"},
        {{L"influence"}, {L"влияние", L"влиять"}, L"влияние"},
        {{L"quotation"}, {L"цитата"}, L"цитата"},
        {{L"quantum theory"}, {L"квантовая теория"}, L"квантовая теория"},
        {{L"recent"}, {L"недавний", L"свежий"}, L"недавний"},
        {{L"riddle"}, {L"загадка"}, L"загадка"},
        {{L"rope"}, {L"верёвка", L"веревка", L"канат"}, L"верёвка"},
        {{L"solution"}, {L"решение"}, L"решение"},
        {{L"stray"}, {L"заблудившийся", L"сбившийся с пути", L"блуждать"}, L"блуждать"},
        {{L"stretch"}, {L"растягивать", L"растягиваться", L"протягивать"}, L"растягивать"},
        {{L"velocity formula"}, {L"формула скорости"}, L"формула скорости"},

        // --- Изображение 2 ---
        {{L"data collection"}, {L"сбор данных"}, L"сбор данных"},
        {{L"digest"}, {L"переваривать", L"усваивать", L"дайджест"}, L"переваривать"},
        {{L"fluid"}, {L"жидкость", L"текучий"}, L"жидкость"},
        {{L"funnel"}, {L"воронка"}, L"воронка"},
        {{L"goods"}, {L"товары", L"груз"}, L"товары"},
        {{L"hammer"}, {L"молоток", L"забивать молотком"}, L"молоток"},
        {{L"investigate"}, {L"исследовать", L"расследовать"}, L"исследовать"},
        {{L"law"}, {L"закон"}, L"закон"},
        {{L"novelty"}, {L"новизна", L"новинка"}, L"новизна"},
        {{L"objective"}, {L"цель", L"задача", L"объективный"}, L"цель"},
        {{L"perspective"}, {L"перспектива", L"точка зрения"}, L"перспектива"},
        {{L"pitch"}, {L"подача", L"презентация", L"высота звука"}, L"презентация"},
        {{L"practical output"}, {L"практический результат", L"практический выход"}, L"практический результат"},
        {{L"properties"}, {L"свойства"}, L"свойства"},
        {{L"scientific advisor"}, {L"научный руководитель", L"научный советник"}, L"научный руководитель"},
        {{L"soil"}, {L"почва", L"грунт"}, L"почва"},
        {{L"solid"}, {L"твёрдый", L"твердый", L"сплошной"}, L"твёрдый"},
        {{L"society"}, {L"общество"}, L"общество"},
        {{L"thesis"}, {L"тезис", L"диссертация"}, L"тезис"},
        {{L"viral"}, {L"вирусный"}, L"вирусный"},
        {{L"viscous"}, {L"вязкий"}, L"вязкий"},

        // --- Изображение 3 ---
        {{L"appeal"}, {L"обращение", L"привлекательность", L"призывать"}, L"обращение"},
        {{L"capture attention"}, {L"привлечь внимание"}, L"привлечь внимание"},
        {{L"conclusion"}, {L"заключение", L"вывод"}, L"вывод"},
        {{L"constituent"}, {L"составляющая", L"компонент", L"избиратель"}, L"компонент"},
        {{L"confuse"}, {L"путать", L"сбивать с толку"}, L"путать"},
        {{L"draft"}, {L"черновик", L"набросок", L"составлять проект"}, L"черновик"},
        {{L"exclamation"}, {L"восклицание"}, L"восклицание"},
        {{L"font"}, {L"шрифт"}, L"шрифт"},
        {{L"frustrate"}, {L"расстраивать", L"срывать"}, L"расстраивать"},
        {{L"gantt chart"}, {L"диаграмма ганта"}, L"диаграмма Ганта"},
        {{L"greet the audience"}, {L"приветствовать аудиторию"}, L"приветствовать аудиторию"},
        {{L"highlight"}, {L"выделять", L"подчёркивать", L"подчеркивать", L"главное событие"}, L"выделять"},
        {{L"insight"}, {L"озарение", L"глубокое понимание"}, L"озарение"},
        {{L"interrupt"}, {L"прерывать"}, L"прерывать"},
        {{L"introduction"}, {L"введение", L"представление"}, L"введение"},
        {{L"launch"}, {L"запуск", L"запускать"}, L"запуск"},
        {{L"outline"}, {L"план", L"контур", L"набросок", L"очерчивать"}, L"план"},
        {{L"overview"}, {L"обзор"}, L"обзор"},
        {{L"punctuation"}, {L"пунктуация", L"знаки препинания"}, L"пунктуация"},
        {{L"run out of time"}, {L"остаться без времени", L"время вышло"}, L"время вышло"},
        {{L"unveil"}, {L"раскрывать", L"представлять"}, L"раскрывать"}
    };

    std::vector<std::size_t> remainingIndices;
    remainingIndices.reserve(vocab.size());
    for (std::size_t i = 0; i < vocab.size(); ++i) {
        remainingIndices.push_back(i);
    }

    std::vector<bool> hadMistake(vocab.size(), false);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> langDist(0, 1);

    int score = 0;
    bool firstRound = true;
    std::wstring feedback = L"";

    std::wcout << L"Тренировка запущена (всего " << vocab.size()
        << L" слов из словаря; угаданные слова больше не повторяются). Для выхода напиши 'exit' или 'выход'.\n\n\n";

    while (!remainingIndices.empty()) {
        std::uniform_int_distribution<std::size_t> pickDist(0, remainingIndices.size() - 1);
        std::size_t pos = pickDist(gen);
        std::size_t idx = remainingIndices[pos];

        int direction = langDist(gen);
        const VocabEntry& current = vocab[idx];

        if (!firstRound && !feedback.empty()) {
            std::wcout << L"\n\n\n" << feedback << L"\n";
        }

        std::wstring targetWord = (direction == 0) ? current.en[0] : current.ru_display;
        if (direction == 0) {
            std::wcout << (firstRound ? L"Слово " : L"Следующее слово ")
                << Color::Yellow << targetWord << Color::Reset
                << L", как это будет по-русски? ";
        }
        else {
            std::wcout << (firstRound ? L"Слово " : L"Следующее слово ")
                << Color::Yellow << targetWord << Color::Reset
                << L", как это будет по-английски? ";
        }
        firstRound = false;

        std::wstring userAnswer;
        if (!std::getline(std::wcin, userAnswer)) {
            break;
        }

        std::wstring normalized = cleanInputW(userAnswer);
        if (normalized == L"exit" || normalized == L"выход") {
            std::wcout << L"\n\n\nИгра окончена. Итоговый счёт: " << score << L" " << pointsWordW(score) << L".\n";
            printMistakesSummary(vocab, hadMistake);
            return 0;
        }

        bool isCorrect = false;
        if (direction == 0) {
            for (const auto& validRu : current.ru) {
                if (normalized == cleanInputW(validRu)) {
                    isCorrect = true;
                    break;
                }
            }
        }
        else {
            for (const auto& validEn : current.en) {
                if (normalized == cleanInputW(validEn)) {
                    isCorrect = true;
                    break;
                }
            }
        }

        if (isCorrect) {
            score += 1;
            remainingIndices.erase(remainingIndices.begin() + static_cast<std::ptrdiff_t>(pos));
            feedback = L"Вы угадали, +1 балл, теперь у вас " + std::to_wstring(score) +
                L" " + pointsWordW(score) + L", осталось слов: " +
                std::to_wstring(remainingIndices.size()) + L", ";
        }
        else {
            score -= 1;
            hadMistake[idx] = true;
            std::wstring rightAns = (direction == 0) ? current.ru[0] : current.en[0];
            std::wstring askedWord = (direction == 0) ? current.en[0] : current.ru_display;
            feedback = std::wstring(Color::Cyan) + askedWord + L" - " + rightAns + Color::Reset + L"\n"
                L"Вы не угадали, -1 балл, теперь у вас " + std::to_wstring(score) +
                L" " + pointsWordW(score) + L", ";
        }
    }

    if (!feedback.empty()) {
        std::wcout << L"\n\n\n" << feedback;
    }
    std::wcout << L"\n\n\nПоздравляю! Вы угадали все " << vocab.size()
        << L" слов из словаря! Итоговый счёт: " << score << L" " << pointsWordW(score) << L".\n";
    printMistakesSummary(vocab, hadMistake);

    return 0;
}