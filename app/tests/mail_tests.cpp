// Message parsing checks. No network, no window.
#include "mail/mime.hpp"
#include <QCoreApplication>
#include <cstdio>

using namespace mail::mime;

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); ++failures; } } while (0)

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);

    CHECK(header("Subject: a\r\n folded\r\nFrom: x\r\n\r\nSubject: body", "subject") == "a folded");
    CHECK(header("From: x\r\n\r\nSubject: body", "Subject").isEmpty());

    CHECK(decodeWords("plain subject") == "plain subject");
    CHECK(decodeWords("=?UTF-8?B?SGVsbG8=?= there") == "Hello there");
    CHECK(decodeWords("=?utf-8?Q?Caf=C3=A9_menu?=") == QString::fromUtf8("Café menu"));
    // One character split across two encoded words.
    CHECK(decodeWords("=?utf-8?Q?Caf=C3?= =?utf-8?Q?=A9?=") == QString::fromUtf8("Café"));
    CHECK(decodeWords("=?windows-1252?Q?it=92s?=") == QString::fromUtf8("it’s"));

    CHECK(bodyText("Content-Type: text/plain\r\n\r\nline one\r\nline two\r\n") == "line one\nline two");
    CHECK(bodyText("Content-Transfer-Encoding: base64\r\n\r\naGVsbG8=") == "hello");
    CHECK(bodyText("Content-Transfer-Encoding: quoted-printable\r\n\r\nlong=\r\nword =3D") == "longword =");

    const QByteArray multi =
        "Content-Type: multipart/mixed; boundary=\"out\"\r\n\r\n"
        "--out\r\nContent-Type: multipart/alternative; boundary=in\r\n\r\n"
        "--in\r\nContent-Type: text/plain; charset=utf-8\r\n\r\nthe plain part\r\n"
        "--in\r\nContent-Type: text/html\r\n\r\n<p>the html part</p>\r\n--in--\r\n"
        "--out\r\nContent-Type: text/plain\r\nContent-Disposition: attachment\r\n\r\nsecret file\r\n"
        "--out--\r\n";
    CHECK(bodyText(multi) == "the plain part");

    const QString html = htmlToText(
        "<html><head><style>p{}</style></head><body><p>Hi&nbsp;&amp; bye</p>"
        "<script>alert(1)</script><!-- note --><img src=\"https://tracker.example/x.png\">"
        "<div>2 &lt; 3 &#x2014; ok</div></body></html>");
    CHECK(html == QString::fromUtf8("Hi & bye\n\n2 < 3 — ok"));

    // Broken input must not crash or hang.
    bodyText("Content-Type: multipart/mixed; boundary=x\r\n\r\n--x\r\n");
    bodyText("Content-Type: multipart/mixed\r\n\r\nno boundary");
    htmlToText("<p unterminated");
    htmlToText(QString("<!--").repeated(100000));
    htmlToText(QString("&").repeated(100000));
    decodeWords("=?utf-8?B?\?\?\?\?=");

    if (!failures) std::printf("mail tests passed\n");
    return failures ? 1 : 0;
}
