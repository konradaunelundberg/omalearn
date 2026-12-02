#include "check.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <map>
#include <numbers>
#include <numeric>
#include <optional>
#include <set>

namespace omalearn::detail {

namespace {

std::u32string decode(std::string_view s)
{
    std::u32string out;
    for (size_t i = 0; i < s.size();) {
        const auto c = std::uint8_t(s[i]);
        int n = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
        char32_t cp = n == 0 ? c : n == 1 ? (c & 0x1F) : n == 2 ? (c & 0x0F) : (c & 0x07);
        ++i;
        for (; n > 0 && i < s.size(); --n, ++i)
            cp = (cp << 6) | (std::uint8_t(s[i]) & 0x3F);
        out += cp;
    }
    return out;
}

std::string encode(const std::u32string &s)
{
    std::string out;
    for (char32_t cp : s) {
        if (cp < 0x80) {
            out += char(cp);
        } else if (cp < 0x800) {
            out += char(0xC0 | (cp >> 6));
            out += char(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out += char(0xE0 | (cp >> 12));
            out += char(0x80 | ((cp >> 6) & 0x3F));
            out += char(0x80 | (cp & 0x3F));
        } else {
            out += char(0xF0 | (cp >> 18));
            out += char(0x80 | ((cp >> 12) & 0x3F));
            out += char(0x80 | ((cp >> 6) & 0x3F));
            out += char(0x80 | (cp & 0x3F));
        }
    }
    return out;
}

char32_t lower(char32_t c)
{
    if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7) || (c >= 0x391 && c <= 0x3A9 && c != 0x3A2) ||
        (c >= 0x410 && c <= 0x42F))
        return c + 0x20;
    if (c >= 0x400 && c <= 0x40F)
        return c + 0x50;
    if (c == 0x178)
        return 0xFF;
    const bool evenUpper = (c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177);
    const bool oddUpper = (c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E);
    if ((evenUpper && c % 2 == 0) || (oddUpper && c % 2 == 1))
        return c + 1;
    return c;
}

/** The letter without its accent, for the Latin letters that have one; '.' keeps the letter. */
constexpr std::string_view LATIN1 = "AAAAAA.CEEEEIIIIDNOOOOO.OUUUUY..aaaaaa.ceeeeiiii.nooooo.ouuuuy.y";
constexpr std::string_view LATIN_A = "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIi..JjKk.LlLlLlLlLlNnNnNn...OoOoOo.."
                                     "RrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZz.";
static_assert(LATIN1.size() == 64 && LATIN_A.size() == 128);

char32_t base(char32_t c)
{
    char b = '.';
    if (c >= 0xC0 && c <= 0xFF)
        b = LATIN1[c - 0xC0];
    else if (c >= 0x100 && c <= 0x17F)
        b = LATIN_A[c - 0x100];
    return b == '.' ? c : char32_t(b);
}

bool isSpace(char32_t c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == 0xA0 || c == 0x202F || c == 0x2009; }

bool isPunctuation(char32_t c)
{
    if (c < 0x80)
        return (c >= '!' && c <= '/') || (c >= ':' && c <= '@') || (c >= '[' && c <= '`') || (c >= '{' && c <= '~');
    return c == 0xA1 || c == 0xAB || c == 0xBB || c == 0xBF || c == 0xB7 || (c >= 0x2010 && c <= 0x2027) ||
           (c >= 0x2039 && c <= 0x203A);
}

std::string normalised(std::string_view text, bool caseSensitive, const std::set<std::string> &rules)
{
    std::u32string s;
    for (char32_t c : decode(text)) {
        if (rules.count("diacritics") && c >= 0x300 && c <= 0x36F)
            continue;
        if (rules.count("punctuation") && isPunctuation(c))
            continue;
        if (rules.count("diacritics"))
            c = base(c);
        if (!caseSensitive)
            c = lower(c);
        s += c;
    }
    if (rules.count("whitespace")) {
        std::u32string out;
        for (char32_t c : s) {
            if (isSpace(c)) {
                if (!out.empty() && out.back() != ' ')
                    out += ' ';
            } else {
                out += c;
            }
        }
        if (!out.empty() && out.back() == ' ')
            out.pop_back();
        s = out;
    }
    return encode(s);
}

std::string trim(std::string_view s)
{
    std::u32string u = decode(s);
    size_t a = 0, b = u.size();
    while (a < b && isSpace(u[a]))
        ++a;
    while (b > a && isSpace(u[b - 1]))
        --b;
    return encode(u.substr(a, b - a));
}

/**
 * A decimal in the course's notation: digits with one decimal mark, optional sign; spaces group
 * thousands. Returned as plain ASCII text with a point, such as "-12.5".
 */
std::optional<std::string> decimalText(std::string_view text, bool comma, std::string &issue)
{
    std::string s;
    for (char32_t c : decode(text)) {
        if (isSpace(c))
            continue;
        if (c == 0x2212)
            c = '-';
        if (c >= 0x80) {
            issue = "not a number";
            return std::nullopt;
        }
        s += char(c);
    }
    const char mark = comma ? ',' : '.';
    const char other = comma ? '.' : ',';
    if (s.find(other) != std::string::npos) {
        issue = comma ? "write decimals with a comma, like 3,5" : "write decimals with a point, like 3.5";
        return std::nullopt;
    }
    size_t i = s.empty() || (s[0] != '-' && s[0] != '+') ? 0 : 1;
    int digits = 0, marks = 0;
    for (size_t j = i; j < s.size(); ++j) {
        if (s[j] >= '0' && s[j] <= '9')
            ++digits;
        else if (s[j] == mark)
            ++marks;
        else
            digits = -1000;
    }
    if (digits <= 0 || marks > 1) {
        issue = "not a number";
        return std::nullopt;
    }
    std::replace(s.begin(), s.end(), mark, '.');
    if (s[0] == '+')
        s.erase(0, 1);
    double v = 0;
    const auto r = std::from_chars(s.data(), s.data() + s.size(), v);
    if (r.ec != std::errc() || r.ptr != s.data() + s.size()) {
        issue = "not a number";
        return std::nullopt;
    }
    return s;
}

/** The value of plain decimal text such as "-12.5". */
double decimalValue(const std::string &s)
{
    double v = 0;
    std::from_chars(s.data(), s.data() + s.size(), v);
    return v;
}

/** A rational number in lowest terms with a positive denominator, for exact comparison (CONT.26). */
struct Ratio
{
    std::int64_t n = 0;
    std::int64_t d = 1;
    bool operator==(const Ratio &) const = default;
};

/** Larger numbers are not compared exactly; 10^18 leaves an int64 room for the checks below. */
constexpr std::int64_t RATIO_LIMIT = 1'000'000'000'000'000'000;

std::optional<std::int64_t> times(std::int64_t a, std::int64_t b)
{
    if (a == 0 || b == 0)
        return 0;
    if ((a < 0 ? -a : a) > RATIO_LIMIT / (b < 0 ? -b : b))
        return std::nullopt;
    return a * b;
}

std::optional<Ratio> ratio(std::int64_t n, std::int64_t d)
{
    if (d == 0)
        return std::nullopt;
    const std::int64_t g = std::gcd(n, d);
    n /= g;
    d /= g;
    return d < 0 ? Ratio{-n, -d} : Ratio{n, d};
}

std::optional<Ratio> divided(const std::optional<Ratio> &a, const std::optional<Ratio> &b)
{
    if (!a || !b || b->n == 0)
        return std::nullopt;
    const auto n = times(a->n, b->d), d = times(a->d, b->n);
    return n && d ? ratio(*n, *d) : std::nullopt;
}

/** The exact value of plain decimal text such as "-12.5". */
std::optional<Ratio> exactDecimal(std::string_view s)
{
    const bool negative = !s.empty() && s[0] == '-';
    std::int64_t n = 0, d = 1;
    int digits = 0;
    bool after = false;
    for (char c : s.substr(negative ? 1 : 0)) {
        if (c == '.') {
            after = true;
            continue;
        }
        if (c < '0' || c > '9' || ++digits > 18)
            return std::nullopt;
        n = n * 10 + (c - '0');
        if (after)
            d *= 10;
    }
    return ratio(negative ? -n : n, d);
}

/** The exact value of a number as JSON holds it, read by its shortest decimal form. */
std::optional<Ratio> exactNumber(double v)
{
    char buffer[400];
    const auto r = std::to_chars(buffer, buffer + sizeof buffer, v, std::chars_format::fixed);
    return r.ec == std::errc() ? exactDecimal(std::string_view(buffer, size_t(r.ptr - buffer))) : std::nullopt;
}

/** The exact value of a number item's `value`: a number, or a fraction of whole numbers "a/b". */
std::optional<Ratio> exactValue(const json &value)
{
    if (value.is_number())
        return exactNumber(value.get<double>());
    if (!value.is_string())
        return std::nullopt;
    const std::string s = value;
    const size_t slash = s.find('/');
    if (slash == std::string::npos)
        return std::nullopt;
    const std::string a = s.substr(0, slash), b = s.substr(slash + 1);
    auto whole = [](const std::string &x) {
        const size_t start = !x.empty() && x[0] == '-' ? 1 : 0;
        return x.size() > start && x.find_first_not_of("0123456789", start) == std::string::npos;
    };
    return whole(a) && whole(b) ? divided(exactDecimal(a), exactDecimal(b)) : std::nullopt;
}

/** A typed number: its value, and its exact value when it has one. */
struct Typed
{
    double value = 0;
    std::optional<Ratio> exact;
};

/** A number as typed: a decimal or a fraction `a/b`, optionally followed by the item's unit. */
std::optional<Typed> number(std::string text, const json &item, bool comma, std::string &issue)
{
    text = trim(text);
    const std::string unit = item.value("unit", "");
    if (!unit.empty() && text.size() >= unit.size() && text.compare(text.size() - unit.size(), unit.size(), unit) == 0)
        text = trim(text.substr(0, text.size() - unit.size()));
    if (text.empty()) {
        issue = "type a number";
        return std::nullopt;
    }
    if (const size_t slash = text.find('/'); slash != std::string::npos) {
        const auto a = decimalText(text.substr(0, slash), comma, issue);
        const auto b = a ? decimalText(text.substr(slash + 1), comma, issue) : std::nullopt;
        if (!b)
            return std::nullopt;
        if (decimalValue(*b) == 0) {
            issue = "cannot divide by zero";
            return std::nullopt;
        }
        return Typed{decimalValue(*a) / decimalValue(*b), divided(exactDecimal(*a), exactDecimal(*b))};
    }
    const auto a = decimalText(text, comma, issue);
    if (!a)
        return std::nullopt;
    return Typed{decimalValue(*a), exactDecimal(*a)};
}

bool near(double x, const json &item, double target)
{
    double allowed = item.contains("relTolerance") ? item["relTolerance"].get<double>() * std::abs(target)
                                                   : item.value("tolerance", 0.0);
    // Room for the rounding of decimal fractions in binary, never for a real difference.
    allowed += 1e-9 * std::max(1.0, std::abs(target));
    return std::abs(x - target) <= allowed;
}

std::vector<int> chosen(const json &v)
{
    std::vector<int> out;
    if (v.is_array())
        for (const json &x : v)
            out.push_back(x.get<int>());
    else
        out.push_back(v.get<int>());
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return out;
}

std::string numberText(double v, bool comma)
{
    char buffer[64];
    const auto r = std::to_chars(buffer, buffer + sizeof buffer, v);
    std::string s(buffer, r.ptr);
    if (comma)
        std::replace(s.begin(), s.end(), '.', ',');
    return s;
}

/**
 * Reads an expression and computes its value (CONT.26): numbers in the course's notation, single
 * letters as variables, π, + − * · × / ÷ ^ ² ³, brackets, `sqrt` and √, and a product written by
 * putting two factors side by side, as in 2x or x(x + 2).
 */
class Expression
{
public:
    Expression(std::string_view text, bool comma, const std::map<char32_t, double> &values)
        : text(decode(text)), mark(comma ? ',' : '.'), values(values)
    {
    }

    /** The value, or nothing when the text is not an expression; NaN or infinite outside its domain. */
    std::optional<double> value()
    {
        const double v = sum();
        return ok && peek() == 0 ? std::optional<double>(v) : std::nullopt;
    }

    /** The variables met while reading. */
    std::set<char32_t> names;

private:
    std::u32string text;
    char32_t mark;
    const std::map<char32_t, double> &values;
    size_t at = 0;
    int depth = 0;
    bool ok = true;

    double fail()
    {
        ok = false;
        return std::nan("");
    }
    char32_t peek()
    {
        while (at < text.size() && isSpace(text[at]))
            ++at;
        return at < text.size() ? text[at] : 0;
    }
    static bool isLetter(char32_t c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
    bool startsFactor(char32_t c) const
    {
        return (c >= '0' && c <= '9') || c == mark || isLetter(c) || c == '(' || c == 0x3C0 || c == 0x221A;
    }

    double sum()
    {
        double v = product();
        for (char32_t c = peek(); ok && (c == '+' || c == '-' || c == 0x2212); c = peek()) {
            ++at;
            v = c == '+' ? v + product() : v - product();
        }
        return v;
    }
    double product()
    {
        double v = unary();
        for (char32_t c = peek(); ok; c = peek()) {
            if (c == '*' || c == 0xB7 || c == 0xD7 || c == 0x22C5) {
                ++at;
                v *= unary();
            } else if (c == '/' || c == 0xF7) {
                ++at;
                v /= unary();
            } else if (startsFactor(c)) {
                v *= power();
            } else {
                break;
            }
        }
        return v;
    }
    double unary()
    {
        const char32_t c = peek();
        if (c == '-' || c == 0x2212 || c == '+') {
            ++at;
            return c == '+' ? unary() : -unary();
        }
        return power();
    }
    double power()
    {
        double base = factor();
        for (char32_t c = peek(); ok && (c == 0xB2 || c == 0xB3); c = peek()) {
            ++at;
            base = std::pow(base, c == 0xB2 ? 2 : 3);
        }
        if (peek() == '^') {
            ++at;
            return std::pow(base, unary());
        }
        return base;
    }
    double factor()
    {
        if (++depth > 100)
            return fail();
        const double v = factorWithin();
        --depth;
        return v;
    }
    double factorWithin()
    {
        const char32_t c = peek();
        if (c == '(') {
            ++at;
            const double v = sum();
            if (peek() != ')')
                return fail();
            ++at;
            return v;
        }
        if (c == 0x221A) {
            ++at;
            return std::sqrt(power());
        }
        if (c == 0x3C0) {
            ++at;
            return std::numbers::pi;
        }
        if (text.compare(at, 4, U"sqrt") == 0) {
            at += 4;
            if (peek() != '(')
                return fail();
            return std::sqrt(factor());
        }
        if (isLetter(c)) {
            ++at;
            names.insert(c);
            const auto found = values.find(c);
            return found == values.end() ? 1.0 : found->second;
        }
        std::string digits;
        while (at < text.size() && ((text[at] >= '0' && text[at] <= '9') || text[at] == mark)) {
            digits += text[at] == mark ? '.' : char(text[at]);
            ++at;
        }
        double v = 0;
        const auto r = std::from_chars(digits.data(), digits.data() + digits.size(), v);
        if (digits.empty() || r.ec != std::errc() || r.ptr != digits.data() + digits.size())
            return fail();
        return v;
    }
};

/** Where an expression is evaluated: values spread over both signs, none of them special. */
constexpr double SAMPLES[] = {0.37, 1.61, -0.83, 2.29, -1.47, 0.71, 3.13, -2.57, 1.09, 0.53, -0.29, 1.93};
constexpr size_t SAMPLE_COUNT = sizeof SAMPLES / sizeof SAMPLES[0];

/** The variables of an expression, or nothing when it does not read as one. */
std::optional<std::set<char32_t>> variables(const std::string &text, bool comma)
{
    const std::map<char32_t, double> none;
    Expression e(text, comma, none);
    if (!e.value())
        return std::nullopt;
    return e.names;
}

/**
 * CONT.26: does `answer` have the value of `expected` at the sample points inside the expected
 * expression's domain (where it has a finite value)? False when there is no such point.
 */
bool sameValue(const std::string &expected, const std::string &answer, bool comma)
{
    const auto a = variables(expected, comma), b = variables(answer, comma);
    if (!a || !b)
        return false;
    std::set<char32_t> names = *a;
    names.insert(b->begin(), b->end());
    int used = 0;
    for (size_t i = 0; i < SAMPLE_COUNT; ++i) {
        std::map<char32_t, double> values;
        size_t j = 0;
        for (char32_t name : names)
            values[name] = SAMPLES[(i + 5 * j++) % SAMPLE_COUNT];
        const std::optional<double> e = Expression(expected, comma, values).value();
        if (!e || !std::isfinite(*e))
            continue;
        const std::optional<double> x = Expression(answer, comma, values).value();
        // Room for rounding in binary, never for a real difference.
        if (!x || !std::isfinite(*x) || std::abs(*x - *e) > 1e-9 * std::max(1.0, std::abs(*e)))
            return false;
        ++used;
    }
    return used > 0;
}

/**
 * CONT.26: text as written, for matching an author's listed forms and answers: spacing and how
 * an operator sign is typed are set aside, a multiplication sign written or left out included.
 * A multiplication sign between two digits, or before a sign, stays: 2*3 does not read as 23,
 * nor x*-2 as x-2.
 */
std::string written(std::string_view text)
{
    std::u32string s;
    for (char32_t c : decode(text)) {
        if (isSpace(c))
            continue;
        s += c == 0x2212 || c == 0x2013 ? U'-' : (c == 0xB7 || c == 0xD7 || c == 0x22C5) ? U'*' : c == 0xF7 ? U'/' : c;
    }
    auto digit = [](char32_t c) { return (c >= '0' && c <= '9') || c == '.' || c == ','; };
    std::u32string out;
    for (size_t i = 0; i < s.size(); ++i) {
        const bool kept =
            i > 0 && i + 1 < s.size() && ((digit(s[i - 1]) && digit(s[i + 1])) || s[i + 1] == '-' || s[i + 1] == '+');
        if (s[i] != '*' || kept)
            out += s[i];
    }
    return encode(out);
}

/**
 * A typed answer with no value, ready to match (CONT.26): as written, with letter case,
 * punctuation or accents also set aside where the item says so (CONT.26; format 1: CONT.48).
 */
std::string textKey(std::string_view text, const json &item)
{
    const bool caseSensitive = item.value("caseSensitive", true);
    const auto rules = item.value("normalize", std::set<std::string>());
    return written(normalised(text, caseSensitive, rules));
}

/** CONT.41: the feedback of the first of `notes` whose `match` satisfies `matches`, or "". */
template <class Match>
std::string noteFor(const json &notes, Match matches)
{
    if (!notes.is_array())
        return "";
    for (const json &n : notes)
        if (n.is_object() && n.contains("match") && n.contains("feedback") && n["feedback"].is_string() && matches(n["match"]))
            return n["feedback"].get<std::string>();
    return "";
}

bool isIndexList(const json &v)
{
    return v.is_number_integer() ||
           (v.is_array() && !v.empty() && std::all_of(v.begin(), v.end(), [](const json &x) { return x.is_number_integer(); }));
}

/** CONT.41: the note that a wrong pick (authored indices, sorted) of a choice or a blank matches. */
std::string optionNote(const json &shown, const std::vector<int> &picked)
{
    return noteFor(shown.value("misconceptions", json::array()),
                   [&](const json &m) { return isIndexList(m) && chosen(m) == picked; });
}

} // namespace

bool decimalComma(const std::string &language)
{
    static const std::set<std::string> comma = {"af", "az", "be", "bg", "bs", "ca", "cs", "da", "de", "el", "es", "et",
                                                "eu", "fi", "fo", "fr", "gl", "hr", "hu", "hy", "id", "is", "it", "ka",
                                                "kk", "ky", "lt", "lv", "mk", "mn", "nb", "nl", "nn", "no", "pl", "pt",
                                                "ro", "ru", "sk", "sl", "sq", "sr", "sv", "tr", "uk", "uz", "vi"};
    static const std::set<std::string> point = {"es-MX", "es-US", "es-PR", "de-CH", "it-CH", "de-LI"};
    if (point.count(language))
        return false;
    return comma.count(language.substr(0, language.find('-')));
}

double guessChance(const json &item)
{
    if (item.value("kind", "") != "choice")
        return 0;
    // A choice served has one right option (CONT.24, CONT.38).
    return 1.0 / std::max(1.0, double(item["options"].size()));
}

bool served(const json &item)
{
    const std::string kind = item.value("kind", "");
    if (kind == "selfrated") // CONT.21, CONT.38
        return false;
    if (kind == "choice") { // CONT.24, CONT.38: exactly one right option
        const json &correct = item.value("correct", json());
        return correct.is_number_integer() || (correct.is_array() && correct.size() == 1);
    }
    return true;
}

Checked checkAnswer(const json &item, const json &answer, const std::vector<int> &order, bool comma,
                    const std::vector<std::vector<int>> &blankOrders)
{
    Checked out;
    const std::string kind = item.value("kind", "");
    auto unreadable = [&](const std::string &issue) {
        out.readable = false;
        out.issue = issue;
        return out;
    };
    auto inRange = [](const json &x, size_t count) { return x.is_number_integer() && x.get<int>() >= 0 && x.get<int>() < int(count); };
    if (kind == "choice") {
        const json &options = item["options"];
        std::vector<int> picked;
        auto index = [&](const json &x) { return inRange(x, options.size()); };
        const bool ok = answer.is_array() ? !answer.empty() && std::all_of(answer.begin(), answer.end(), index) : index(answer);
        if (!ok)
            return unreadable("choose an option");
        for (int shown : chosen(answer))
            picked.push_back(order.empty() ? shown : order[size_t(shown)]);
        std::sort(picked.begin(), picked.end());
        for (int p : picked)
            out.response += (out.response.empty() ? "" : "; ") + options[size_t(p)].get<std::string>();
        out.correct = picked == chosen(item["correct"]);
        if (!out.correct)
            out.note = optionNote(item, picked); // CONT.41
        return out;
    }
    if (kind == "select") {
        // CONT.42: one option chosen in every blank; right only when every blank holds its right option.
        const json &blanks = item["blanks"];
        if (!answer.is_array() || answer.size() != blanks.size())
            return unreadable("choose an option in every blank");
        for (size_t k = 0; k < blanks.size(); ++k)
            if (!inRange(answer[k], blanks[k]["options"].size()))
                return unreadable("choose an option in every blank");
        out.correct = true;
        for (size_t k = 0; k < blanks.size(); ++k) {
            const json &blank = blanks[k];
            const int shown = answer[k];
            const int picked = k < blankOrders.size() && !blankOrders[k].empty() ? blankOrders[k][size_t(shown)] : shown;
            out.response += (k == 0 ? "" : "; ") + blank["options"][size_t(picked)].get<std::string>();
            if (std::vector<int>{picked} == chosen(blank["correct"]))
                continue;
            out.correct = false;
            // CONT.41: the note of each blank answered wrong, in the order of the blanks.
            const std::string note = optionNote(blank, {picked});
            if (!note.empty())
                out.note += (out.note.empty() ? "" : "\n\n") + note;
        }
        return out;
    }
    if (kind == "stepped")
        return unreadable("answer the parts one at a time");
    if (!answer.is_string() && !(kind == "number" && answer.is_number()))
        return unreadable("type an answer");
    if (kind == "text") {
        // CONT.26: a typed answer with no value matches one the author listed, read as written.
        const std::string typed = answer;
        out.response = trim(typed);
        if (out.response.empty())
            return unreadable("type an answer");
        const std::string mine = textKey(typed, item);
        for (const json &a : item["accept"])
            out.correct = out.correct || textKey(a.get<std::string>(), item) == mine;
        if (!out.correct) // CONT.41
            out.note = noteFor(item.value("misconceptions", json::array()),
                               [&](const json &m) { return m.is_string() && textKey(m.get<std::string>(), item) == mine; });
        return out;
    }
    if (kind == "number") {
        std::string issue;
        const std::optional<Typed> x = answer.is_number()
                                           ? std::optional<Typed>(Typed{answer.get<double>(), exactNumber(answer.get<double>())})
                                           : number(answer.get<std::string>(), item, comma, issue);
        if (!x)
            return unreadable(issue);
        out.response = answer.is_number() ? numberText(x->value, comma) : trim(answer.get<std::string>());
        // CONT.48: a format-1 item keeps the tolerance its author set; otherwise the value must be
        // the same exactly (CONT.26). A note's value is matched the same way (CONT.41).
        const bool tolerant = item.contains("tolerance") || item.contains("relTolerance");
        auto same = [&](const json &value) {
            if (tolerant)
                return value.is_number() && near(x->value, item, value.get<double>());
            const std::optional<Ratio> expected = exactValue(value);
            return x->exact && expected && *x->exact == *expected;
        };
        out.correct = same(item["value"]);
        if (!out.correct)
            out.note = noteFor(item.value("misconceptions", json::array()), same);
        return out;
    }
    if (kind == "expression") {
        const std::string typed = answer;
        out.response = trim(typed);
        if (out.response.empty())
            return unreadable("type an answer");
        if (!variables(typed, comma))
            return unreadable("not an expression");
        // CONT.26: the same value at the sample points, and one of the listed forms when there are some.
        out.correct = sameValue(item["value"], typed, comma);
        if (out.correct && item.contains("forms")) {
            bool listed = false;
            for (const json &form : item["forms"])
                listed = listed || written(form.get<std::string>()) == written(typed);
            out.correct = listed;
        }
        // CONT.41: a note matches an answer of its value by the rule of CONT.26, which on a
        // question with forms also asks that the answer read the same as the note.
        const bool hasForms = item.contains("forms");
        if (!out.correct)
            out.note = noteFor(item.value("misconceptions", json::array()), [&](const json &m) {
                return m.is_string() && sameValue(m.get<std::string>(), typed, comma) &&
                       (!hasForms || written(m.get<std::string>()) == written(typed));
            });
        return out;
    }
    return unreadable("this item is not checked by rule");
}

Checked checkPart(const json &item, size_t part, const json &answer, const std::vector<int> &order, bool comma,
                  const std::vector<std::vector<int>> &blankOrders)
{
    const json &parts = item.value("parts", json::array());
    if (part >= parts.size()) {
        Checked out;
        out.readable = false;
        out.issue = "this question has no such part";
        return out;
    }
    return checkAnswer(parts[part], answer, order, comma, blankOrders);
}

std::vector<int> blankMarkers(const std::string &prompt)
{
    // CONT.42: a blank is written [[n]], n a whole number from 1.
    std::vector<int> out;
    for (size_t at = prompt.find("[["); at != std::string::npos; at = prompt.find("[[", at + 2)) {
        size_t end = at + 2;
        while (end < prompt.size() && end < at + 6 && prompt[end] >= '0' && prompt[end] <= '9')
            ++end;
        if (end > at + 2 && prompt.compare(end, 2, "]]") == 0)
            out.push_back(std::stoi(prompt.substr(at + 2, end - at - 2)));
    }
    return out;
}

Step stepAfter(const json &item, size_t part, bool correct)
{
    // CONT.27: a wrong part ends the question as wrong; the last part right makes it right.
    const bool last = part + 1 >= item.value("parts", json::array()).size();
    return {!correct || last, correct && last};
}

std::string expressionIssue(const json &item, bool comma)
{
    if (!item.contains("value") || !item["value"].is_string())
        return "";
    const std::string value = item["value"];
    if (!variables(value, comma))
        return "value: not an expression" + std::string(comma ? " (decimals are written with a comma)" : "");
    if (!sameValue(value, value, comma))
        return "value: has no value at any sample point";
    for (const json &form : item.value("forms", json::array()))
        if (form.is_string() && !sameValue(value, form, comma))
            return "forms: " + form.get<std::string>() + " does not have the value of " + value;
    return "";
}

std::string expectedText(const json &item, bool comma)
{
    const std::string kind = item.value("kind", "");
    if (kind == "choice") {
        std::string out;
        for (int i : chosen(item["correct"]))
            out += (out.empty() ? "" : "; ") + item["options"][size_t(i)].get<std::string>();
        return out;
    }
    if (kind == "select") { // CONT.42: the right option of each blank
        std::string out;
        for (const json &blank : item["blanks"])
            for (int i : chosen(blank["correct"]))
                out += (out.empty() ? "" : "; ") + blank["options"][size_t(i)].get<std::string>();
        return out;
    }
    if (kind == "text")
        return item["accept"][0];
    if (kind == "number") {
        const std::string unit = item.value("unit", "");
        const json &value = item["value"];
        return (value.is_string() ? value.get<std::string>() : numberText(value.get<double>(), comma)) +
               (unit.empty() ? "" : " " + unit);
    }
    if (kind == "expression") // the required form when there is one
        return item.contains("forms") && !item["forms"].empty() ? item["forms"][0] : item["value"];
    if (kind == "stepped") {
        std::string out;
        for (const json &part : item["parts"])
            out += (out.empty() ? "" : "; ") + expectedText(part, comma);
        return out;
    }
    return item.value("answer", "");
}

} // namespace omalearn::detail
