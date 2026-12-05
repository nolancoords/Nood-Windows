#pragma once
#include <QByteArray>
#include <QString>

// Just enough of RFC 5322 / MIME to show a message as plain text.
// Everything here treats its input as untrusted. HTML is reduced to text, so
// nothing in a message is ever rendered, loaded or run.
namespace mail::mime {

// The unfolded value of a header, or empty. `name` is matched without case.
QByteArray header(const QByteArray& message, const QByteArray& name);
// A raw header value as display text (RFC 2047 "=?charset?B?...?=" words).
QString decodeWords(const QByteArray& value);
// The readable body: text/plain if there is one, otherwise HTML as text.
QString bodyText(const QByteArray& message);
QString htmlToText(const QString& html);

}  // namespace mail::mime
