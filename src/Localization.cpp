// UTF-8 file (it contains French and Arabic text). The build uses /utf-8 on MSVC.
#include "Localization.h"
#include <fstream>
#include <algorithm>
#include <array>
#include <map>
#include <vector>

namespace Loc {
    namespace {
        Language current = Language::English;

        const std::map<std::string, std::array<std::string, 2>>& table() {
            static const std::map<std::string, std::array<std::string, 2>> t = {
            { "SETTINGS",{ "PARAMÈTRES", "الإعدادات" } },
            { "EXIT",{ "QUITTER", "خروج" } },
            { "Arrows / mouse to choose, Enter to confirm",{ "Flèches / souris pour choisir, Entrée pour valider", "الأسهم أو الفأرة للاختيار، Enter للتأكيد" } },
            { "Play",{ "Jouer", "العب" } },
            { "Characters",{ "Personnages", "الشخصيات" } },
            { "Settings",{ "Paramètres", "الإعدادات" } },
            { "Exit",{ "Quitter", "خروج" } },
            { "CHARACTER",{ "PERSONNAGE", "الشخصية" } },
            { "CHOOSE YOUR CHARACTER",{ "CHOISIS TON PERSONNAGE", "اختر شخصيتك" } },
            { "Aymen",{ "Aymen", "أيمن" } },
            { "Ihab",{ "Ihab", "إيهاب" } },
            { "Achraf",{ "Achraf", "أشرف" } },
            { "SELECTED",{ "CHOISI", "تم الاختيار" } },
            { "Click to choose",{ "Clique pour choisir", "انقر للاختيار" } },
            { "Left/Right or click: choose    Enter / Esc: back",{ "Gauche/Droite ou clic : choisir    Entrée / Échap : retour", "يمين/يسار أو نقر: اختيار    Enter / Esc: رجوع" } },
            { "GRAPHICS",{ "GRAPHISMES", "الرسومات" } },
            { "Particles",{ "Particules", "الجسيمات" } },
            { "ON",{ "OUI", "تشغيل" } },
            { "OFF",{ "NON", "إيقاف" } },
            { "CONTROLS",{ "COMMANDES", "التحكم" } },
            { "SOUNDS",{ "SONS", "الأصوات" } },
            { "LANGUAGE",{ "LANGUE", "اللغة" } },
            { "BACK",{ "RETOUR", "رجوع" } },
            { "CONTINUE",{ "CONTINUER", "متابعة" } },
            { "RESTART",{ "RECOMMENCER", "إعادة" } },
            { "MAIN MENU",{ "MENU PRINCIPAL", "القائمة الرئيسية" } },
            { "PAUSED",{ "PAUSE", "إيقاف مؤقت" } },
            { "STAGE",{ "NIVEAU", "المرحلة" } },
            { "LOCKED",{ "VERROUILLÉ", "مقفلة" } },
            { "NEXT STAGE",{ "NIVEAU SUIVANT", "المرحلة التالية" } },
            { "GAME COMPLETE",{ "JEU TERMINÉ", "اكتملت اللعبة" } },
            { "GATE QUESTION",{ "QUESTION DE LA PORTE", "سؤال البوابة" } },
            { "Correct!  The gate opens  -  click or press Enter",{ "Correct !  La porte s'ouvre  -  clic ou Entrée", "إجابة صحيحة!  تُفتح البوابة  -  اضغط أو Enter" } },
            { "Wrong answer.  The stage restarts from the beginning  -  click or press Enter",{ "Mauvaise réponse.  Le niveau recommence depuis le début  -  clic ou Entrée", "إجابة خاطئة.  ستُعاد المرحلة من البداية  -  اضغط أو Enter" } },
            { "Choose with the mouse or keys 1-4 / Up-Down + Enter",{ "Souris ou touches 1-4 / Haut-Bas + Entrée", "بالفأرة أو المفاتيح 1-4 / أعلى-أسفل + Enter" } },
            { "SELECT STAGE",{ "CHOISIR LE NIVEAU", "اختر المرحلة" } },
            { "NO HEARTS LEFT",{ "PLUS DE CŒURS", "لا قلوب متبقية" } },
            { "YOU WIN!",{ "VOUS AVEZ GAGNÉ !", "لقد فزت!" } },
            { "YOU LOSE",{ "VOUS AVEZ PERDU", "لقد خسرت" } },
            { "Click or press Enter to continue",{ "Clic ou Entrée pour continuer", "انقر أو اضغط Enter للمتابعة" } },
            { "Collect all the keys to open the portal",{ "Prenez toutes les clés pour ouvrir le portail", "اجمع كل المفاتيح لفتح البوابة" } },
            { "Correct!  Next question  -  click or press Enter",{ "Correct !  Question suivante  -  clic ou Entrée", "إجابة صحيحة!  السؤال التالي  -  اضغط أو Enter" } },
            { "Wrong answer.  You lose  -  click or press Enter",{ "Mauvaise réponse.  Vous perdez  -  clic ou Entrée", "إجابة خاطئة.  لقد خسرت  -  اضغط أو Enter" } },
            { "You are trapped in an underground world, Below the Light.\nTo get out you must go through several stages: collect keys, open doors and answer questions.\nYou have 3 hearts in every stage: each fall costs one heart.\nGood luck!",
              { "Vous êtes prisonnier d'un monde souterrain, Below the Light.\nPour en sortir, vous devez traverser plusieurs niveaux : ramasser des clés, ouvrir des portes et répondre à des questions.\nVous avez 3 cœurs par niveau : chaque chute coûte un cœur.\nBonne chance !",
                "أنت محبوس داخل عالم تحت الأرض، Below the Light.\nللخروج منه يجب أن تعبر عدة مراحل: جمع المفاتيح، وفتح الأبواب، والإجابة على الأسئلة.\nلديك 3 قلوب في كل مرحلة: كل سقطة تنقص قلباً.\nبالتوفيق!" } },
            { "You fell 3 times.\nThe stage starts again from the beginning.",
              { "Vous êtes tombé 3 fois.\nLe niveau recommence depuis le début.", "سقطت 3 مرات.\nستُعاد المرحلة من البداية." } },
            { "You answered all three final questions.\nYou are free: you leave the underground world and see the light again.",
              { "Vous avez répondu aux trois questions finales.\nVous êtes libre : vous quittez le monde souterrain et revoyez la lumière.",
                "أجبت على الأسئلة الثلاثة الأخيرة.\nلقد أصبحت حراً: تخرج من العالم تحت الأرض وترى النور من جديد." } },
            { "You failed the final gate.\nYou must start again from stage 1, and stages 2 to 5 are locked again.",
              { "Vous avez échoué à la porte finale.\nVous recommencez au niveau 1, et les niveaux 2 à 5 sont de nouveau verrouillés.",
                "فشلت عند البوابة الأخيرة.\nستبدأ من المرحلة 1 من جديد، وتُقفل المراحل من 2 إلى 5 مرة أخرى." } },
            { "Click or press Enter to choose",{ "Clic ou Entrée pour choisir", "انقر أو اضغط Enter للاختيار" } },
            { "STAGE COMPLETE",{ "NIVEAU TERMINÉ", "اكتملت المرحلة" } },
            { "Click or press Enter: main menu",{ "Clic ou Entrée : menu principal", "انقر أو اضغط Enter: القائمة الرئيسية" } },
            { "Click an option    Esc: continue    Enter: main menu",{ "Cliquez sur une option    Échap : continuer    Entrée : menu principal", "انقر على خيار    Esc: متابعة    Enter: القائمة الرئيسية" } },
            { "Keys",{ "Clés", "المفاتيح" } },
            { "Falls",{ "Chutes", "السقطات" } },
            { "MENU",{ "MENU", "القائمة" } },
            { "Move",{ "Marche", "الحركة" } },
            { "Run",{ "Course", "الجري" } },
            { "Jump",{ "Saut", "القفز" } },
            { "Move left",{ "Aller à gauche", "التحرك يسارا" } },
            { "Move right",{ "Aller à droite", "التحرك يمينا" } },
            { "Restart level",{ "Recommencer le niveau", "إعادة المرحلة" } },
            { "RESET TO DEFAULTS",{ "RÉINITIALISER", "استعادة الافتراضي" } },
            { "press a key...",{ "appuyez sur une touche...", "اضغط مفتاحا..." } },
            { "Press the new key   (Esc = cancel)",{ "Appuyez sur la nouvelle touche   (Échap = annuler)", "اضغط المفتاح الجديد   (Esc = إلغاء)" } },
            { "Mouse or arrows to choose    Click / Enter: change    Right-click / Delete: clear    Esc: back",{ "Souris ou flèches : choisir    Clic / Entrée : changer    Clic droit / Suppr : effacer    Échap : retour", "الفأرة أو الأسهم للاختيار    نقر / Enter: تغيير    نقر يمين / Delete: مسح    Esc: رجوع" } },
            { "Menu: move over item",{ "Menu : survol", "القائمة: التمرير" } },
            { "Menu: choose item",{ "Menu : choix", "القائمة: الاختيار" } },
            { "Landing",{ "Atterrissage", "الهبوط" } },
            { "Footsteps",{ "Pas", "الخطوات" } },
            { "Collect key",{ "Prendre une clé", "جمع المفتاح" } },
            { "Open door",{ "Ouvrir la porte", "فتح الباب" } },
            { "Fall / death",{ "Chute / mort", "السقوط / الموت" } },
            { "Checkpoint",{ "Point de contrôle", "نقطة الحفظ" } },
            { "Stage complete",{ "Niveau terminé", "اكتمال المرحلة" } },
            { "Sound effects",{ "Effets sonores", "المؤثرات الصوتية" } },
            { "Volume",{ "Volume", "الصوت" } },
            { "Sound",{ "Son", "صوت" } },
            { "Click < > or Left/Right to change (it plays)    Click the name / Enter: listen again    Esc: back",{ "Cliquez sur < > ou gauche/droite pour changer (le son joue)    Clic sur le nom / Entrée : réécouter    Échap : retour", "انقر < > أو يمين/يسار للتغيير (يتم تشغيله)    انقر الاسم / Enter: إعادة الاستماع    Esc: رجوع" } },
            { "Display mode",{ "Mode d'affichage", "وضع العرض" } },
            { "Resolution",{ "Résolution", "الدقة" } },
            { "FPS limit",{ "Limite FPS", "حد الإطارات (FPS)" } },
            { "Show FPS",{ "Afficher les FPS", "إظهار FPS" } },
            { "VSync",{ "VSync", "VSync" } },
            { "Unlimited",{ "Illimité", "غير محدود" } },
            { "Windowed",{ "Fenêtré", "نافذة" } },
            { "Borderless fullscreen",{ "Plein écran sans bordure", "ملء الشاشة بلا إطار" } },
            { "Fullscreen",{ "Plein écran", "ملء الشاشة" } },
            { "screen size",{ "taille de l'écran", "حجم الشاشة" } },
            { "(your screen)",{ "(votre écran)", "(شاشتك)" } },
            { "(bigger than screen)",{ "(plus grand que l'écran)", "(أكبر من الشاشة)" } },
            { "APPLY",{ "APPLIQUER", "تطبيق" } },
            { "Press APPLY to use the new settings",{ "Appuyez sur APPLIQUER pour utiliser les nouveaux paramètres", "اضغط تطبيق لاستخدام الإعدادات الجديدة" } },
            { "Current settings are applied",{ "Les paramètres actuels sont appliqués", "الإعدادات الحالية مطبقة" } },
            { "The picture keeps its 16:9 shape (black bars on other shapes). Sizes bigger than your screen are shrunk to fit.",{ "L'image garde le format 16:9 (bandes noires sinon). Les tailles plus grandes que l'écran sont réduites.", "تحافظ الصورة على نسبة 16:9 (أشرطة سوداء عند اختلاف النسبة). الأحجام الأكبر من الشاشة يتم تصغيرها." } },
            { "Up/Down: choose    Left/Right or click: change    Esc: back",{ "Haut/Bas : choisir    Gauche/Droite ou clic : changer    Échap : retour", "أعلى/أسفل: اختيار    يمين/يسار أو نقر: تغيير    Esc: رجوع" } }
            };
            return t;
        }

        // ---- Arabic shaping: every letter has up to 4 shapes depending on its neighbours ----
        struct Letter { char32_t base, isolated; bool dual; };   // dual = also joins to the next letter
        const Letter letters[] = {
            { 0x0621, 0xFE80, false },{ 0x0622, 0xFE81, false },{ 0x0623, 0xFE83, false },{ 0x0624, 0xFE85, false },
            { 0x0625, 0xFE87, false },{ 0x0626, 0xFE89, true },{ 0x0627, 0xFE8D, false },{ 0x0628, 0xFE8F, true },
            { 0x0629, 0xFE93, false },{ 0x062A, 0xFE95, true },{ 0x062B, 0xFE99, true },{ 0x062C, 0xFE9D, true },
            { 0x062D, 0xFEA1, true },{ 0x062E, 0xFEA5, true },{ 0x062F, 0xFEA9, false },{ 0x0630, 0xFEAB, false },
            { 0x0631, 0xFEAD, false },{ 0x0632, 0xFEAF, false },{ 0x0633, 0xFEB1, true },{ 0x0634, 0xFEB5, true },
            { 0x0635, 0xFEB9, true },{ 0x0636, 0xFEBD, true },{ 0x0637, 0xFEC1, true },{ 0x0638, 0xFEC5, true },
            { 0x0639, 0xFEC9, true },{ 0x063A, 0xFECD, true },{ 0x0641, 0xFED1, true },{ 0x0642, 0xFED5, true },
            { 0x0643, 0xFED9, true },{ 0x0644, 0xFEDD, true },{ 0x0645, 0xFEE1, true },{ 0x0646, 0xFEE5, true },
            { 0x0647, 0xFEE9, true },{ 0x0648, 0xFEED, false },{ 0x0649, 0xFEEF, false },{ 0x064A, 0xFEF1, true },
        };

        const Letter* findLetter(char32_t c) {
            for (const Letter& l : letters)
                if (l.base == c) return &l;
            return nullptr;
        }

        bool isArabic(char32_t c) { return c >= 0x0600 && c <= 0x06FF; }
        bool isLatin(char32_t c) { return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }

        std::u32string utf8ToUtf32(const std::string& s) {
            std::u32string out;
            for (std::size_t i = 0; i < s.size();) {
                const unsigned char c = static_cast<unsigned char>(s[i]);
                const int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
                char32_t cp = n == 1 ? c : c & (0xFF >> (n + 1));
                for (int k = 1; k < n && i + k < s.size(); ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
                out.push_back(cp);
                i += n;
            }
            return out;
        }

        std::u32string shape(const std::u32string& in) {
            std::u32string out;
            bool prevJoins = false;   // does the previous letter connect to this one?
            for (std::size_t i = 0; i < in.size(); ++i) {
                const Letter* cur = findLetter(in[i]);
                if (!cur) { out.push_back(in[i]); prevJoins = false; continue; }

                // lam + alef make one combined shape
                if (in[i] == 0x0644 && i + 1 < in.size()) {
                    const char32_t next = in[i + 1];
                    char32_t lig = 0;
                    if (next == 0x0622) lig = 0xFEF5;
                    else if (next == 0x0623) lig = 0xFEF7;
                    else if (next == 0x0625) lig = 0xFEF9;
                    else if (next == 0x0627) lig = 0xFEFB;
                    if (lig) {
                        out.push_back(prevJoins ? lig + 1 : lig);
                        prevJoins = false;
                        ++i;
                        continue;
                    }
                }
                const Letter* nxt = i + 1 < in.size() ? findLetter(in[i + 1]) : nullptr;
                const bool nextJoins = cur->dual && nxt && nxt->base != 0x0621;
                char32_t form = cur->isolated;
                if (cur->dual) form += prevJoins ? (nextJoins ? 3 : 1) : (nextJoins ? 2 : 0);
                else if (prevJoins) form += 1;
                out.push_back(form);
                prevJoins = cur->dual;
            }
            return out;
        }

        // Right-to-left display: the line is reversed, but every Latin "word group" (identifiers, code such as
        // "p->f();", "a == b", "Enter / Esc", numbers) keeps its own left-to-right order.
        std::u32string reorder(const std::u32string& s) {
            auto word = [](char32_t c) { return isLatin(c) || c == '_'; };
            auto symbol = [](char32_t c) { return c > 32 && c < 127; };
            auto mirrored = [](char32_t c) -> char32_t {
                switch (c) {
                case '(': return ')'; case ')': return '(';
                case '[': return ']'; case ']': return '[';
                case '{': return '}'; case '}': return '{';
                default: return c;
                }
                };
            const std::size_t n = s.size();
            std::vector<std::u32string> parts;                 // in logical order
            for (std::size_t i = 0; i < n;) {
                if (!word(s[i])) { parts.emplace_back(1, mirrored(s[i])); ++i; continue; }
                std::size_t k = i, last = i;                   // [i, last) = the Latin group
                int depth = 0;
                while (k < n) {
                    const char32_t c = s[k];
                    if (word(c)) { ++k; last = k; }
                    else if (c == ' ') {                       // a space stays inside the group if code / Latin goes on after it
                        std::size_t m = k;
                        while (m < n && s[m] == ' ') ++m;
                        if (m < n && symbol(s[m]) && !(s[m] == ')' && depth == 0)) k = m; else break;
                    }
                    else if (c == '(' || c == '[' || c == '{') { ++depth; ++k; }
                    else if (c == ')' || c == ']' || c == '}') { if (depth == 0) break; --depth; ++k; last = k; }
                    else if (symbol(c)) { ++k; if (c == ';' || c == '>' || c == '*' || c == '"' || c == '\'' || c == '=') last = k; }
                    else break;
                }
                parts.emplace_back(s.substr(i, last - i));
                i = last;
            }
            std::u32string out;
            for (auto it = parts.rbegin(); it != parts.rend(); ++it) out += *it;
            return out;
        }
    }  // namespace

    void set(Language l) { current = l; }
    Language get() { return current; }

    void load(const std::filesystem::path& file) {
        std::ifstream in(file);
        int v = 0;
        if (in >> v && v >= 0 && v <= 2) current = static_cast<Language>(v);
    }

    void save(const std::filesystem::path& file) {
        std::ofstream out(file);
        out << static_cast<int>(current) << '\n';
    }

    std::string tr(const std::string& english) {
        if (current == Language::English) return english;
        // a selected menu item is drawn as "~  TEXT  ~": translate only the text inside
        if (english.size() > 8 && english.compare(0, 3, "~  ") == 0 && english.compare(english.size() - 3, 3, "  ~") == 0)
            return "~  " + tr(english.substr(3, english.size() - 6)) + "  ~";
        const auto it = table().find(english);
        if (it == table().end()) return english;
        return it->second[current == Language::French ? 0 : 1];
    }

    sf::String ui(const std::string& utf8) {
        std::u32string text = utf8ToUtf32(utf8);
        bool arabic = false;
        for (char32_t c : text) arabic = arabic || isArabic(c);
        if (arabic) text = shape(text);   // letters joined, line not reversed (the mode chosen after testing in the game)
        return sf::String(text);
    }
}  // namespace Loc
