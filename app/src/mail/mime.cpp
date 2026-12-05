#include "mime.hpp"
#include <QList>
#include <QRegularExpression>
#include <QStringDecoder>

namespace mail::mime {
namespace {

constexpr int kMaxDepth = 8;  // nested multiparts

QString decodeCharset(const QByteArray& bytes, QByteArray charset) {
    charset = charset.trimmed().toLower();
    // Very common in mail, and not built into every Qt. Latin-1 labels are
    // treated as Windows-1252, as browsers do.
    if (charset == "windows-1252" || charset == "cp1252" || charset == "iso-8859-1") {
        static const char16_t high[32] = {
            0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
            0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x017D, 0x008F,
            0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
            0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178};
        QString out = QString::fromLatin1(bytes);
        for (QChar& c : out)
            if (c.unicode() >= 0x80 && c.unicode() <= 0x9F) c = QChar(high[c.unicode() - 0x80]);
        return out;
    }
    if (!charset.isEmpty() && charset != "utf-8" && charset != "us-ascii") {
        QStringDecoder decoder(charset.constData());
        if (decoder.isValid()) return decoder.decode(bytes);
    }
    return QString::fromUtf8(bytes);
}

QByteArray decodeQuotedPrintable(const QByteArray& in, bool inHeader) {
    QByteArray out;
    out.reserve(in.size());
    for (qsizetype i = 0; i < in.size(); ++i) {
        const char c = in[i];
        if (inHeader && c == '_') {
            out += ' ';
        } else if (c != '=') {
            out += c;
        } else if (i + 1 < in.size() && in[i + 1] == '\n') {
            i += 1;  // soft line break
        } else if (i + 2 < in.size() && in[i + 1] == '\r' && in[i + 2] == '\n') {
            i += 2;
        } else {
            bool ok = false;
            const int value = i + 2 < in.size() ? in.mid(i + 1, 2).toInt(&ok, 16) : 0;
            if (ok) {
                out += static_cast<char>(value);
                i += 2;
            } else {
                out += c;
            }
        }
    }
    return out;
}

void split(const QByteArray& entity, QByteArray& head, QByteArray& body) {
    const qsizetype crlf = entity.indexOf("\r\n\r\n");
    const qsizetype lf = entity.indexOf("\n\n");
    if (crlf >= 0 && (lf < 0 || crlf < lf)) {
        head = entity.left(crlf);
        body = entity.mid(crlf + 4);
    } else if (lf >= 0) {
        head = entity.left(lf);
        body = entity.mid(lf + 2);
    } else {
        head = entity;
        body.clear();
    }
}

// A parameter such as charset or boundary from a Content-Type value.
QByteArray parameter(const QByteArray& value, const QByteArray& name) {
    const QRegularExpression re(
        ";\\s*" + QRegularExpression::escape(QString::fromLatin1(name)) +
            "\\s*=\\s*(?:\"([^\"]*)\"|([^;\\s]+))",
        QRegularExpression::CaseInsensitiveOption);
    const auto match = re.match(QString::fromLatin1(value));
    if (!match.hasMatch()) return {};
    return (match.captured(1).isEmpty() ? match.captured(2) : match.captured(1)).toLatin1();
}

QList<QByteArray> parts(const QByteArray& body, const QByteArray& boundary) {
    QList<QByteArray> result;
    const QByteArray mark = "--" + boundary;
    qsizetype from = 0, start = -1;
    while (true) {
        const qsizetype at = body.indexOf(mark, from);
        if (at < 0) break;
        from = at + mark.size();
        if (at > 0 && body[at - 1] != '\n') continue;
        if (start >= 0) result.append(body.mid(start, at - start));
        if (body.mid(from, 2) == "--") return result;  // closing delimiter
        const qsizetype end = body.indexOf('\n', from);
        if (end < 0) return result;
        start = end + 1;
        from = start;
    }
    if (start >= 0) result.append(body.mid(start));  // truncated message
    return result;
}

struct Text {
    QString plain, html;
};

void collect(const QByteArray& entity, int depth, Text& out) {
    if (depth > kMaxDepth) return;
    QByteArray head, body;
    split(entity, head, body);
    const QByteArray type = header(head, "Content-Type");
    const QByteArray kind = type.split(';').value(0).trimmed().toLower();
    if (header(head, "Content-Disposition").trimmed().toLower().startsWith("attachment")) return;

    if (kind.startsWith("multipart/")) {
        const QByteArray boundary = parameter(type, "boundary");
        if (boundary.isEmpty()) return;
        for (const QByteArray& part : parts(body, boundary)) collect(part, depth + 1, out);
        return;
    }
    const bool html = kind == "text/html";
    if (!html && !kind.isEmpty() && kind != "text/plain") return;

    const QByteArray encoding = header(head, "Content-Transfer-Encoding").trimmed().toLower();
    if (encoding == "base64") body = QByteArray::fromBase64(body);
    else if (encoding == "quoted-printable") body = decodeQuotedPrintable(body, false);
    QString& target = html ? out.html : out.plain;
    const QString text = decodeCharset(body, parameter(type, "charset"));
    if (!target.isEmpty() && !text.isEmpty()) target += "\n";
    target += text;
}

}  // namespace

QByteArray header(const QByteArray& message, const QByteArray& name) {
    QByteArray value;
    bool found = false;
    for (QByteArray line : message.split('\n')) {
        if (line.endsWith('\r')) line.chop(1);
        if (line.isEmpty()) break;  // end of headers
        const bool folded = line[0] == ' ' || line[0] == '\t';
        if (found) {
            if (!folded) break;
            value += ' ' + line.trimmed();
        } else if (!folded && line.size() > name.size() && line[name.size()] == ':' &&
                   line.left(name.size()).toLower() == name.toLower()) {
            value = line.mid(name.size() + 1).trimmed();
            found = true;
        }
    }
    return value;
}

QString decodeWords(const QByteArray& value) {
    static const QRegularExpression word("=\\?([^?\\s]+)\\?([bBqQ])\\?([^?\\s]*)\\?=");
    // Latin-1 keeps one character per byte, so match offsets are byte offsets.
    const QString raw = QString::fromLatin1(value);
    QString out;
    QByteArray pending, charset;  // adjacent words can split one UTF-8 character
    auto flush = [&] {
        if (!pending.isEmpty()) out += decodeCharset(pending, charset);
        pending.clear();
    };
    qsizetype last = 0;
    auto it = word.globalMatch(raw);
    while (it.hasNext()) {
        const auto match = it.next();
        const QByteArray gap = value.mid(last, match.capturedStart() - last);
        const QByteArray next = match.captured(1).toLatin1().split('*').value(0).toLower();
        const bool adjacent = last > 0 && gap.trimmed().isEmpty();
        if (!adjacent || next != charset) flush();
        if (!adjacent) out += QString::fromUtf8(gap);
        charset = next;
        const QByteArray data = match.captured(3).toLatin1();
        pending += match.captured(2).toLower() == "b" ? QByteArray::fromBase64(data)
                                                      : decodeQuotedPrintable(data, true);
        last = match.capturedEnd();
    }
    flush();
    out += QString::fromUtf8(value.mid(last));
    return out;
}

QString htmlToText(const QString& html) {
    // A single pass, so a hostile message cannot make this run for a long time.
    static const QStringList hidden = {"script", "style", "head", "title"};
    static const QStringList breaks = {"br", "p", "div", "tr", "li", "table",
                                       "h1", "h2", "h3", "h4", "h5", "h6", "blockquote"};
    QString out;
    QString skipping;  // inside this hidden element
    const qsizetype size = html.size();
    for (qsizetype i = 0; i < size;) {
        const QChar c = html[i];
        if (c == '<') {
            if (html.mid(i, 4) == "<!--") {
                const qsizetype end = html.indexOf("-->", i + 4);
                i = end < 0 ? size : end + 3;
                continue;
            }
            const qsizetype end = html.indexOf('>', i + 1);
            if (end < 0) break;
            qsizetype n = i + 1;
            const bool closing = n < end && html[n] == '/';
            if (closing) ++n;
            QString tag;
            while (n < end && html[n].isLetterOrNumber()) tag += html[n++].toLower();
            i = end + 1;
            if (!skipping.isEmpty()) {
                if (closing && tag == skipping) skipping.clear();
            } else if (!closing && hidden.contains(tag)) {
                skipping = tag;
            } else if (breaks.contains(tag)) {
                out += '\n';
            } else if (tag == "td" || tag == "th") {
                out += ' ';
            }
            continue;
        }
        if (!skipping.isEmpty()) {
            ++i;
            continue;
        }
        if (c == '&') {
            const qsizetype end = html.indexOf(';', i + 1);
            if (end > i && end - i <= 10) {
                const QString name = html.mid(i + 1, end - i - 1);
                uint code = 0;
                bool ok = false;
                if (name.startsWith("#x", Qt::CaseInsensitive)) code = name.mid(2).toUInt(&ok, 16);
                else if (name.startsWith('#')) code = name.mid(1).toUInt(&ok, 10);
                else {
                    ok = true;
                    if (name == "amp") code = '&';
                    else if (name == "lt") code = '<';
                    else if (name == "gt") code = '>';
                    else if (name == "quot") code = '"';
                    else if (name == "apos") code = '\'';
                    else if (name == "nbsp") code = ' ';
                    else if (name == "rsquo") code = 0x2019;
                    else if (name == "lsquo") code = 0x2018;
                    else if (name == "ldquo") code = 0x201C;
                    else if (name == "rdquo") code = 0x201D;
                    else if (name == "ndash") code = 0x2013;
                    else if (name == "mdash") code = 0x2014;
                    else if (name == "hellip") code = 0x2026;
                    else if (name == "copy") code = 0xA9;
                    else ok = false;
                }
                if (ok && code > 0 && code <= 0x10FFFF) {
                    const char32_t point = code;
                    out += QString::fromUcs4(&point, 1);
                    i = end + 1;
                    continue;
                }
            }
        }
        // Line breaks in the HTML source are just spaces.
        out += c.isSpace() ? QChar(' ') : c;
        ++i;
    }
    static const QRegularExpression spaces("[ \\x{00A0}\\x{200B}\\x{200C}\\x{034F}]+");
    static const QRegularExpression edges(" ?\\n ?");
    static const QRegularExpression blank("\\n{3,}");
    out.replace(spaces, " ").replace(edges, "\n").replace(blank, "\n\n");
    return out.trimmed();
}

QString bodyText(const QByteArray& message) {
    Text text;
    collect(message, 0, text);
    QString result = text.plain.trimmed().isEmpty() ? htmlToText(text.html) : text.plain;
    result.replace("\r\n", "\n");
    return result.trimmed();
}

}  // namespace mail::mime
