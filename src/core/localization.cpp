// ps5-homebrew-ui - Localization and locale-aware formatting.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/localization.hpp"
#include <algorithm>
#include <iterator>
namespace hui::i18n
{
namespace
{
std::string normalize(std::string_view tag)
{
    std::string s(tag.substr(0, tag.find_first_of(".@")));
    for (char &c : s)
        if (c == '_')
            c = '-';
        else if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c + 32);
    return s;
}
std::string pseudo(std::string s)
{
    std::string out = "[!";
    for (char c : s)
    {
        out += c;
        if (std::string_view("aeiouAEIOU").find(c) != std::string_view::npos)
            out += c;
    }
    return out + " !]";
}
std::string pad(int n)
{
    return (n < 10 ? "0" : "") + std::to_string(n);
}
} // namespace
std::string_view ps5_language(int code)
{
    static constexpr std::string_view tags[] = {
        "ja",      "en", "fr", "es", "de", "it", "nl",    "pt",    "ru", "ko",     "zh-Hant",
        "zh-Hans", "fi", "sv", "da", "no", "pl", "pt-BR", "en-GB", "tr", "es-419", "ar",
        "fr-CA",   "cs", "hu", "el", "ro", "th", "vi",    "id",    "uk"};
    return code >= 0 && static_cast<std::size_t>(code) < std::size(tags) ? tags[code] : "en";
}
void Locale::select(std::string_view tag)
{
    auto s = normalize(tag);
    if (s != selected_)
    {
        selected_ = s;
        ++revision_;
    }
}
void Locale::set_system(std::string_view tag)
{
    system_ = normalize(tag);
    if (system_.empty())
        system_ = "en";
    ++revision_;
}
void Locale::install(std::string_view tag, const Catalog &messages)
{
    auto &catalog = catalogs_[normalize(tag)];
    for (auto &[key, value] : messages)
        catalog[key] = value;
    ++revision_;
}
std::string_view Locale::base() const
{
    return std::string_view(language()).substr(0, language().find('-'));
}
bool Locale::rtl() const
{
    return base() == "ar" || base() == "he" || base() == "fa" || base() == "ur";
}
const std::string *Locale::lookup(std::string_view tag, std::string_view key) const
{
    auto it = catalogs_.find(tag);
    if (it == catalogs_.end())
        return nullptr;
    auto msg = it->second.find(key);
    return msg == it->second.end() ? nullptr : &msg->second;
}
std::string Locale::translate(std::string_view key) const
{
    if (key.empty())
        return {};
    if (auto *exact = lookup(language(), key))
        return *exact;
    if (base() == "zh" && (language().starts_with("zh-tw") || language().starts_with("zh-hk") ||
                           language().starts_with("zh-hant")))
        if (auto *msg = lookup("zh-hant", key))
            return *msg;
    const auto *msg = lookup(base(), key);
    if (!msg)
        msg = lookup("en", key);
    std::string value = msg ? *msg : std::string(key);
    return language() == "en-xa" ? pseudo(value) : value;
}
std::string_view Locale::category(std::uint64_t n) const
{
    auto b = base();
    if (b == "ja" || b == "zh" || b == "ko")
        return "other";
    if (b == "ar")
    {
        if (n == 0)
            return "zero";
        if (n == 2)
            return "two";
        if (n % 100 >= 3 && n % 100 <= 10)
            return "few";
        if (n % 100 >= 11)
            return "many";
    }
    if (n == 0 && (b == "fr" || (b == "pt" && language() != "pt-pt")))
        return "one";
    return n == 1 ? "one" : "other";
}
std::string Locale::plural(std::string_view key, std::uint64_t n) const
{
    auto stem = std::string(key) + ".";
    auto id = stem + std::string(category(n));
    auto s = translate(id);
    if (s == id)
        s = translate(stem + "other");
    auto count = number(n);
    for (auto at = s.find('#'); at != std::string::npos; at = s.find('#', at + count.size()))
        s.replace(at, 1, count);
    return s;
}
std::string Locale::digits(std::string s) const
{
    if (base() != "ar")
        return s;
    std::string out;
    for (char c : s)
        if (c >= '0' && c <= '9')
        {
            out += static_cast<char>(0xd9);
            out += static_cast<char>(0xa0 + c - '0');
        }
        else
            out += c;
    return out;
}
std::string Locale::number(std::uint64_t n) const
{
    auto s = std::to_string(n);
    auto b = base();
    const char *sep = b == "ar"                             ? "٬"
                      : b == "fr"                           ? " "
                      : b == "pt" || b == "es" || b == "de" ? "."
                                                            : ",";
    for (auto i = s.size(); i > 3; i -= 3)
        s.insert(i - 3, sep);
    return digits(s);
}
std::string Locale::date(int year, int month, int day) const
{
    auto y = std::to_string(year), m = pad(month), d = pad(day);
    if (base() == "ja" || base() == "zh")
        return y + "年" + m + "月" + d + "日";
    if (base() == "ko")
        return y + ". " + m + ". " + d + ".";
    if (base() == "en" && language() != "en-gb")
        return m + "/" + d + "/" + y;
    return digits(d + "/" + m + "/" + y);
}
std::string Locale::file_size(std::uint64_t bytes) const
{
    static constexpr const char *units[] = {"B", "KiB", "MiB", "GiB", "TiB", "PiB", "EiB"};
    std::size_t i = 0;
    std::uint64_t scale = 1;
    while (bytes / scale >= 1024 && i + 1 < std::size(units))
    {
        scale *= 1024;
        ++i;
    }
    const auto tenth = ((bytes % scale) * 10 + scale / 2) / scale;
    auto s = number(bytes / scale + tenth / 10);
    if (tenth % 10)
    {
        auto b = base();
        s += b == "ar" ? "٫" : b == "fr" || b == "pt" || b == "es" || b == "de" ? "," : ".";
        s += digits(std::to_string(tenth % 10));
    }
    return s + " " + translate(units[i]);
}

Locale &current()
{
    static Locale locale = []
    {
        Locale l;
        l.install("en", {{"selected.other", "# selected"},
                         {"results.one", "# result"},
                         {"results.other", "# results"}});
        l.install("ar", {{"results.zero", "لا نتائج"},
                         {"results.two", "نتيجتان"},
                         {"results.few", "# نتائج"},
                         {"results.many", "# نتيجة"}});
        l.install("fr",
                  {{"B", "o"}, {"KiB", "Kio"}, {"MiB", "Mio"}, {"GiB", "Gio"}, {"TiB", "Tio"}});
        static constexpr const char *tags[] = {"es", "fr", "pt", "ar", "ja", "zh", "zh-hant", "ko"};
        struct Entry
        {
            const char *key;
            const char *values[std::size(tags)];
        };
        static constexpr Entry messages[] = {
            {"selected.other",
             {"# seleccionados", "Sélection : #", "# selecionados", "المحدد: #", "# 件選択中",
              "已选 # 项", "已選 # 項", "#개 선택"}},
            {"selected.one",
             {"# seleccionado", "Sélection : #", "# selecionado", "المحدد: #", "# 件選択中",
              "已选 # 项", "已選 # 項", "#개 선택"}},
            {"Second shelf only",
             {"Solo segunda fila", "Deuxième rangée", "Só segunda fila", "الرف الثاني فقط",
              "2段目のみ", "仅第二行", "僅第二列", "두 번째 줄만"}},
            {"Catalog order",
             {"Orden del catálogo", "Ordre du catalogue", "Ordem do catálogo", "ترتيب الكتالوج",
              "カタログ順", "目录顺序", "目錄順序", "목록 순서"}},
            {"Title A to Z",
             {"Título de A a Z", "Titre de A à Z", "Título de A a Z", "العنوان من أ إلى ي",
              "タイトル順", "按标题排序", "按標題排序", "제목순"}},
            {"Search titles",
             {"Buscar títulos", "Rechercher un titre", "Buscar títulos", "البحث في العناوين",
              "タイトルを検索", "搜索标题", "搜尋標題", "제목 검색"}},
            {"Filters",
             {"Filtros", "Filtres", "Filtros", "عوامل التصفية", "フィルター", "筛选", "篩選",
              "필터"}},
            {"Apply", {"Aplicar", "Appliquer", "Aplicar", "تطبيق", "適用", "应用", "套用", "적용"}},
            {"Clear filters",
             {"Borrar filtros", "Effacer les filtres", "Limpar filtros", "مسح المرشحات", "解除",
              "清除筛选", "清除篩選", "필터 초기화"}},
            {"Search and filter",
             {"Buscar y filtrar", "Rechercher et filtrer", "Buscar e filtrar", "البحث والتصفية",
              "検索と絞り込み", "搜索和筛选", "搜尋和篩選", "검색 및 필터"}},
            {"Sort", {"Ordenar", "Trier", "Ordenar", "ترتيب", "並べ替え", "排序", "排序", "정렬"}},
            {"In progress",
             {"En curso", "En cours", "Em andamento", "قيد التنفيذ", "処理中", "进行中", "進行中",
              "진행 중"}},
            {"Paused",
             {"En pausa", "En pause", "Pausado", "متوقف مؤقتًا", "一時停止中", "已暂停", "已暫停",
              "일시 중지"}},
            {"Failed", {"Error", "Échec", "Falhou", "فشل", "失敗", "失败", "失敗", "실패"}},
            {"Complete",
             {"Completado", "Terminé", "Concluído", "مكتمل", "完了", "完成", "完成", "완료"}},
            {"Queued",
             {"En cola", "En attente", "Na fila", "في الانتظار", "待機中", "排队中", "排隊中",
              "대기 중"}},
            {"Transfers",
             {"Transferencias", "Transferts", "Transferências", "عمليات النقل", "転送", "传输",
              "傳輸", "전송"}},
            {"Cancel transfer?",
             {"¿Cancelar transferencia?", "Annuler le transfert ?", "Cancelar transferência?",
              "هل تريد إلغاء النقل؟", "転送を中止しますか？", "取消传输？", "取消傳輸？",
              "전송을 취소할까요?"}},
            {"Keep",
             {"Continuar", "Continuer", "Continuar", "متابعة", "続行", "继续", "繼續", "계속"}},
            {"Cancel transfer",
             {"Cancelar envío", "Annuler", "Cancelar", "إلغاء النقل", "転送を中止", "取消传输",
              "取消傳輸", "전송 취소"}},
            {"Transfer history",
             {"Historial de transferencias", "Historique des transferts",
              "Histórico de transferências", "سجل النقل", "転送履歴", "传输记录", "傳輸記錄",
              "전송 기록"}},
            {"Confirm to pause",
             {"Confirmar para pausar", "Confirmer pour suspendre", "Confirme para pausar",
              "أكد للإيقاف المؤقت", "決定で一時停止", "确认暂停", "確認暫停",
              "확인하여 일시 중지"}},
            {"Confirm to resume",
             {"Confirmar para reanudar", "Confirmer pour reprendre", "Confirme para retomar",
              "أكد للاستئناف", "決定で再開", "确认继续", "確認繼續", "확인하여 재개"}},
            {"Confirm to retry",
             {"Confirmar para reintentar", "Confirmer pour réessayer",
              "Confirme para tentar de novo", "أكد لإعادة المحاولة", "決定で再試行", "确认重试",
              "確認重試", "확인하여 재시도"}},
            {"The queue is empty",
             {"La cola está vacía", "La file est vide", "A fila está vazia", "قائمة الانتظار فارغة",
              "転送待ちはありません", "队列为空", "佇列為空", "대기열이 비어 있습니다"}},
            {"Language", {"Idioma", "Langue", "Idioma", "اللغة", "言語", "语言", "語言", "언어"}},
            {"System",
             {"Sistema", "Système", "Sistema", "النظام", "システム", "系统", "系統", "시스템"}},
            {"results.one",
             {"# resultado", "# résultat", "# resultado", "نتيجة واحدة", "# 件", "# 个结果",
              "# 個結果", "결과 #개"}},
            {"results.other",
             {"# resultados", "# résultats", "# resultados", "# نتيجة", "# 件", "# 个结果",
              "# 個結果", "결과 #개"}},
            {"Space", {"Espacio", "Espace", "Espaço", "مسافة", "空白", "空格", "空格", "공백"}},
            {"Done", {"Listo", "Terminé", "Pronto", "تم", "完了", "完成", "完成", "완료"}},
        };
        for (std::size_t i = 0; i < std::size(tags); ++i)
        {
            Catalog catalog;
            for (const auto &m : messages)
                catalog.emplace(m.key, m.values[i]);
            l.install(tags[i], catalog);
        }
        return l;
    }();
    return locale;
}
} // namespace hui::i18n
