#include "markdown.h"

#include <QHash>
#include <QRegularExpression>

namespace {

const QHash<QString, QString> SYMBOLS{
    {"times", "×"}, {"cdot", "·"}, {"div", "÷"}, {"pm", "±"}, {"mp", "∓"}, {"le", "≤"}, {"leq", "≤"},
    {"ge", "≥"}, {"geq", "≥"}, {"ne", "≠"}, {"neq", "≠"}, {"approx", "≈"}, {"equiv", "≡"}, {"sim", "∼"},
    {"infty", "∞"}, {"to", "→"}, {"rightarrow", "→"}, {"leftarrow", "←"}, {"Rightarrow", "⇒"},
    {"Leftrightarrow", "⇔"}, {"in", "∈"}, {"notin", "∉"}, {"subset", "⊂"}, {"subseteq", "⊆"}, {"cup", "∪"},
    {"cap", "∩"}, {"emptyset", "∅"}, {"forall", "∀"}, {"exists", "∃"}, {"neg", "¬"}, {"land", "∧"},
    {"lor", "∨"}, {"sum", "∑"}, {"prod", "∏"}, {"int", "∫"}, {"partial", "∂"}, {"nabla", "∇"},
    {"degree", "°"}, {"circ", "∘"}, {"angle", "∠"}, {"perp", "⊥"}, {"parallel", "∥"}, {"ldots", "…"},
    {"cdots", "⋯"}, {"dots", "…"}, {"alpha", "α"}, {"beta", "β"}, {"gamma", "γ"}, {"delta", "δ"},
    {"epsilon", "ε"}, {"varepsilon", "ε"}, {"zeta", "ζ"}, {"eta", "η"}, {"theta", "θ"}, {"iota", "ι"},
    {"kappa", "κ"}, {"lambda", "λ"}, {"mu", "μ"}, {"nu", "ν"}, {"xi", "ξ"}, {"pi", "π"}, {"rho", "ρ"},
    {"sigma", "σ"}, {"tau", "τ"}, {"phi", "φ"}, {"varphi", "φ"}, {"chi", "χ"}, {"psi", "ψ"},
    {"omega", "ω"}, {"Gamma", "Γ"}, {"Delta", "Δ"}, {"Theta", "Θ"}, {"Lambda", "Λ"}, {"Pi", "Π"},
    {"Sigma", "Σ"}, {"Phi", "Φ"}, {"Psi", "Ψ"}, {"Omega", "Ω"}, {"%", "%"}, {"{", "{"}, {"}", "}"},
    {",", " "}, {";", " "}, {"quad", "  "}, {"qquad", "    "}, {"left", ""}, {"right", ""}, {"displaystyle", ""}};

const QString SUPER_FROM = "0123456789+-=()ni", SUPER_TO = "⁰¹²³⁴⁵⁶⁷⁸⁹⁺⁻⁼⁽⁾ⁿⁱ";
const QString SUB_FROM = "0123456789+-=()", SUB_TO = "₀₁₂₃₄₅₆₇₈₉₊₋₌₍₎";

QString math(const QString &tex);

/** A braced group or one character at `i`, moving `i` past it. */
QString argument(const QString &tex, qsizetype &i)
{
    while (i < tex.size() && tex[i] == ' ')
        ++i;
    if (i >= tex.size())
        return {};
    if (tex[i] != '{')
        return QString(tex[i++]);
    int depth = 0;
    const qsizetype start = i + 1;
    for (; i < tex.size(); ++i) {
        depth += tex[i] == '{' ? 1 : tex[i] == '}' ? -1 : 0;
        if (depth == 0)
            break;
    }
    return tex.mid(start, i++ - start);
}

QString script(const QString &text, const QString &from, const QString &to, const QString &fallback)
{
    QString out;
    for (QChar c : text) {
        const qsizetype k = from.indexOf(c);
        if (k < 0)
            return fallback + (text.size() > 1 ? "(" + text + ")" : text);
        out += to[k];
    }
    return out;
}

QString grouped(const QString &s) { return s.size() <= 1 || s.contains(QRegularExpression("^[\\w.]+$")) ? s : "(" + s + ")"; }

QString math(const QString &tex)
{
    QString out;
    for (qsizetype i = 0; i < tex.size();) {
        const QChar c = tex[i];
        if (c == '\\') {
            qsizetype j = i + 1;
            while (j < tex.size() && tex[j].isLetter())
                ++j;
            if (j == i + 1 && j < tex.size())
                ++j; // \, \% \{
            const QString name = tex.mid(i + 1, j - i - 1);
            i = j;
            if (name == "frac" || name == "dfrac" || name == "tfrac") {
                const QString a = math(argument(tex, i)), b = math(argument(tex, i));
                out += grouped(a) + "/" + grouped(b);
            } else if (name == "sqrt") {
                out += "√" + grouped(math(argument(tex, i)));
            } else if (name == "text" || name == "mathrm" || name == "mathbf" || name == "mathit" || name == "operatorname") {
                out += argument(tex, i);
            } else if (SYMBOLS.contains(name)) {
                out += SYMBOLS[name];
            } else {
                out += name; // \sin, \log, and anything unknown, as written
            }
        } else if (c == '^' || c == '_') {
            ++i;
            const QString arg = math(argument(tex, i));
            out += c == '^' ? script(arg, SUPER_FROM, SUPER_TO, "^") : script(arg, SUB_FROM, SUB_TO, "_");
        } else if (c == '{' || c == '}') {
            ++i;
        } else {
            out += c;
            ++i;
        }
    }
    return out;
}

/** A Markdown code span around `text`, with a fence its content does not contain. */
QString codeSpan(const QString &text)
{
    QString fence = "`";
    while (text.contains(fence))
        fence += "`";
    return fence + " " + text + " " + fence;
}

} // namespace

QString markdownForQt(const QString &text)
{
    QString out;
    bool inCode = false;
    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar c = text[i];
        if (c == '`')
            inCode = !inCode;
        if (c == '\\' && i + 1 < text.size() && text[i + 1] == '$') {
            out += "\\$";
            ++i;
            continue;
        }
        if (c != '$' || inCode) {
            out += c;
            continue;
        }
        const bool display = i + 1 < text.size() && text[i + 1] == '$';
        const QString close = display ? "$$" : "$";
        const qsizetype end = text.indexOf(close, i + close.size());
        if (end < 0) {
            out += c;
            continue;
        }
        const QString tex = text.mid(i + close.size(), end - i - close.size()).trimmed();
        out += display ? "\n\n" + codeSpan(math(tex)) + "\n\n" : codeSpan(math(tex));
        i = end + close.size() - 1;
    }
    return out;
}
