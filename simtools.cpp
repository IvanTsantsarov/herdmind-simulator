#include <openssl/aes.h>
#include <openssl/cmac.h>
#include <openssl/evp.h>
#include <openssl/core_names.h>
#include <QCryptographicHash>
#include <QIODevice>
#include <QRandomGenerator>
#include <QUdpSocket>
#include <QFile>
#include <QFileInfo>
#include <fstream>
#include <QClipboard>
#include <QGuiApplication>
#include <QPushButton>
#include <QTextBlock>

#include "simtools.h"
#include "defines_settings.h"
#include "hardware/tools.h"

SimTools::HarmonicsGenerator::HarmonicsGenerator(const Params& p)
{
    mCenters.reserve(p.count);
    mAmplitudes.reserve(p.count);
    mLength.reserve(p.count);

    for( auto i = 0; i < p.count; i++) {
        mAmplitudes.append( Tools::rnd(p.ampMin, p.ampMax) );
        mLength.append( Tools::rnd(p.wavelenMin, p.wavelenMax) );
        mCenters.append( QVector2D(Tools::rnd(-p.radius, p.radius), Tools::rnd(-p.radius, p.radius)) );
    }
}

float SimTools::HarmonicsGenerator::sum(float x, float y, float angle) {
    float result = 0.0f;
    QVector2D o(x, y);
    for( auto i = 0; i < mAmplitudes.count(); i ++ ) {
        QVector2D d = mCenters[i] - o;
        float distance = d.length();
        float len = mLength[i];
        float len_inv = 1.0f/len;
        int waves = distance * len_inv;
        float phase = (distance - waves * len) * len_inv * 2.0f * M_PI;
        result += mAmplitudes[i] * sinf( phase + angle );
    }
    return result;
}

QVector2D SimTools::rotated(const QVector2D &v, float deg)
{
    float rad = qDegreesToRadians(deg);
    float sina = sinf(rad);
    float cosa = cosf(rad);
    return QVector2D( v.x()*cosa - v.y() * sina, v.x()*sina + v.y()*cosa  );
}

float SimTools::clamped(float val, float min, float max)
{
    if( val > max ) return max;
    if( val < min ) return min;
    return val;
}



////////////////////////////////////////////////////////////////////////////////////////////////////
/// Lorawan simulation
////////////////////////////////////////////////////////////////////////////////////////////////////
///

QByteArray SimTools::encryptAES( const QByteArray& block, const QByteArray& key )
{
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    QByteArray out(16, 0);

    int outLen = 0;

    EVP_EncryptInit_ex(ctx, EVP_aes_128_ecb(), nullptr,
                       reinterpret_cast<const unsigned char*>(key.data()),
                       nullptr);

    EVP_CIPHER_CTX_set_padding(ctx, 0);

    EVP_EncryptUpdate(ctx,
                      reinterpret_cast<unsigned char*>(out.data()), &outLen,
                      reinterpret_cast<const unsigned char*>(block.data()), 16);

    EVP_CIPHER_CTX_free(ctx);

    return out;
}


QByteArray SimTools::aesCmac( const QByteArray& data, const QByteArray& key )
{
    EVP_MAC* mac = EVP_MAC_fetch(nullptr, "CMAC", nullptr);
    EVP_MAC_CTX* ctx = EVP_MAC_CTX_new(mac);

    OSSL_PARAM params[] = {
        OSSL_PARAM_construct_utf8_string(
            OSSL_MAC_PARAM_CIPHER,
            const_cast<char*>("AES-128-CBC"), 0),
        OSSL_PARAM_END
    };

    EVP_MAC_init(ctx,
                 reinterpret_cast<const unsigned char*>(key.data()),
                 key.size(),
                 params);

    EVP_MAC_update(ctx,
                   reinterpret_cast<const unsigned char*>(data.data()),
                   data.size());

    unsigned char out[16];
    size_t outLen = 0;

    EVP_MAC_final(ctx, out, &outLen, sizeof(out));

    EVP_MAC_CTX_free(ctx);
    EVP_MAC_free(mac);

    return QByteArray(reinterpret_cast<char*>(out), 16);
}

int SimTools::gen(int minVal, int maxVal)
{
    return QRandomGenerator::global()->bounded(minVal, maxVal);
}

QByteArray SimTools::genHex(int bytesCount, char delimeter)
{
    QByteArray result;
    int charsCount = bytesCount*2;
    result.reserve(charsCount);

    for( auto i = 0; i < charsCount; i ++) {
        int v = gen(0, 15 );
        int ch = v < 10 ? v + '0' : v + 'A' - 10;
        result.append(ch);
        if(delimeter && (i&1) && (i < (charsCount-1)) ) {
            result.append(delimeter);
        }
    }

    return result;
}

QByteArray SimTools::fileRead(const QString &path, bool *isOk)
{
    QFile file( path );
    if ( file.open(QIODevice::ReadOnly) )
    {
        if( isOk ) {
            *isOk = true;
        }
        return file.readAll();
    }

    if( isOk ) {
        *isOk = false;
    }

    return QByteArray();
}

bool SimTools::fileExists(const QString &path)
{
    bool isFileExisting = QFile::exists(path);
    return isFileExisting;
}

bool SimTools::fileWrite(const QString &path, const QByteArray &content, bool isOverwrite)
{
    if( !isOverwrite && QFile::exists(path) ) {
        qDebug() << "File will not be overwritten:" << path;
        return true;
    }

    QFile file( path );
    if ( file.open(QIODevice::WriteOnly) )
    {
        QTextStream stream( &file );
        stream << content;
        return stream.status() == QTextStream::Ok;
    } else {
        qCritical() << "Error opening for writing" << path;
    }

    return false;
}

bool SimTools::fileCompare(const QString &pathFile1, const QString &pathFile2, bool* isOk )
{
    QFile f1(pathFile1);
    QFile f2(pathFile2);

    if(isOk) *isOk = true;

    if( f1.size() != f2.size() ) {
        return false;
    }

    QByteArray data1 = SimTools::fileRead(pathFile1, isOk);
    if( isOk && !*isOk) return false;

    QByteArray data2 = SimTools::fileRead(pathFile2, isOk);
    if( isOk && !*isOk) return false;

    const QByteArray md51 = QCryptographicHash::hash(data1, QCryptographicHash::Md5);
    const QByteArray md52 = QCryptographicHash::hash(data2, QCryptographicHash::Md5);

    return md51 == md52;
}

// returns true if pathFile1 is newer than pathFile2
bool SimTools::fileIsNewer(const QString &pathFile1, const QString &pathFile2)
{
    QFileInfo file1(pathFile1);
    QFileInfo file2(pathFile2);
    QDateTime tm1 = file1.lastModified();
    QDateTime tm2 = file2.lastModified();

    return tm1 > tm2;
}

bool SimTools::fileRestoreResources(const QString &fileName)
{
    QString srcPath = "://" + fileName;
    QString dstPath = fileName;
    bool areDifferent = false;
    bool isExists = false;

    if( !QFile::exists(dstPath) ) {
        areDifferent = true;
    }else {
        isExists = true;
        bool isOk = false;
        areDifferent = !SimTools::fileCompare(srcPath, dstPath, &isOk);
        if( !isOk ) {
            qCritical() << "Files" << srcPath << dstPath << "error";
            return false;
        }
    }

    if( !areDifferent ) {
        return true;
    }

    if( !SimTools::fileIsNewer(srcPath, dstPath) ) {
        qInfo() << "Destination file" << dstPath << "is newer than" << srcPath << "and will NOT be overwritten.";
        return true;
    }

    QFile f(srcPath);

    if( isExists ) {
        if( !QFile::remove(fileName)) {
            qCritical() << "Error restoring res file - destination file not writable:" << fileName;
            return false;
        }
    }

    if( !f.copy(fileName) ) {
        qCritical() << "Error restoring res file" << fileName << f.errorString();
        return false;
    }

    f.close();

    QFile dstFile(fileName);

    if( !dstFile.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner) ) {
        qCritical() << "Error seting write permission to" << fileName << f.errorString();
        return false;
    }

    dstFile.flush();
    dstFile.close();

    qInfo() << "File" << fileName << " restored from resources.";

    return true;
}

void SimTools::clipboardCopy(const QString &txt)
{
    QClipboard *clipboard = QGuiApplication::clipboard();
    // QString originalText = clipboard->text();
    clipboard->setText(txt);
}

void SimTools::setWidgetImage(QWidget *w, const QImage &img)
{
    QSize sz = img.size();
    w->setMaximumSize(sz);
    w->setMinimumSize(sz);
    QPalette p = w->palette();

    double dpr = w->window() ? w->window()->devicePixelRatioF() : 1.0;

    QImage crispImg = img;
    crispImg.setDevicePixelRatio(dpr);

    p.setBrush(w->backgroundRole(), QBrush(crispImg) );
    w->setPalette(p);

    w->setAutoFillBackground(true);
    w->update();
}

void SimTools::setBtnImage(QPushButton *btn, const QImage &img)
{
    setWidgetImage(btn, img);
    btn->setFlat(true);
    btn->setText("");
}

void SimTools::setWidgetBackColor(QWidget *w, const QColor &col)
{
    QPalette p = w->palette();
    p.setBrush(w->backgroundRole(), QBrush(col) );
    w->setPalette(p);
    w->setAutoFillBackground(true);
    w->update();
}

QString SimTools::translateCyrilic(const QString &str) {
    // Static map initialized once for performance
    static const QHash<char16_t, QString> cyrToLat = {
        {u'А', "A"},  {u'Б', "B"},  {u'В', "V"},  {u'Г', "G"},  {u'Д', "D"},
        {u'Е', "E"},  {u'Ё', "Yo"}, {u'Ж', "Zh"}, {u'З', "Z"},  {u'И', "I"},
        {u'Й', "Y"},  {u'К', "K"},  {u'Л', "L"},  {u'М', "M"},  {u'Н', "N"},
        {u'О', "O"},  {u'П', "P"},  {u'Р', "R"},  {u'С', "S"},  {u'Т', "T"},
        {u'У', "U"},  {u'Ф', "F"},  {u'Х', "H"}, {u'Ц', "Ts"}, {u'Ч', "Ch"},
        {u'Ш', "Sh"}, {u'Щ', "Sht"},{u'Ъ', "A"},   {u'Ы', "Y"},  {u'Ь', ""},
        {u'Э', "E"},  {u'Ю', "Yu"}, {u'Я', "Ya"},

        {u'а', "a"},  {u'б', "b"},  {u'в', "v"},  {u'г', "g"},  {u'д', "d"},
        {u'е', "e"},  {u'ё', "yo"}, {u'ж', "zh"}, {u'з', "z"},  {u'и', "i"},
        {u'й', "y"},  {u'к', "k"},  {u'л', "l"},  {u'м', "m"},  {u'н', "n"},
        {u'о', "o"},  {u'п', "p"},  {u'р', "r"},  {u'с', "s"},  {u'т', "t"},
        {u'у', "u"},  {u'ф', "f"},  {u'х', "h"}, {u'ц', "ts"}, {u'ч', "ch"},
        {u'ш', "sh"}, {u'щ', "sht"},{u'ъ', "a"},   {u'ы', "y"},  {u'ь', ""},
        {u'э', "e"},  {u'ю', "yu"}, {u'я', "ya"}
    };

    QString result;
    result.reserve(str.length() * 2); // Reserve memory to prevent reallocations

    for (const QChar &ch : str) {
        auto it = cyrToLat.find(ch.unicode());
        if (it != cyrToLat.end()) {
            result.append(*it);
        } else {
            result.append(ch); // Keep spaces, punctuation, and existing Latin characters
        }
    }

    return result;
}

SimTools::SimTools(const QSettings &settings)
{
    mAppId  = SimTools::readBytearraySettingsValue(settings, CHIRPSTACK_SECTION, "appId");

    mBolusProfileId  = SimTools::readBytearraySettingsValue(settings, CHIRPSTACK_SECTION, "bolusProfileId");
    mCollarProfileId  = SimTools::readBytearraySettingsValue(settings, CHIRPSTACK_SECTION,"collarProfileId");
    mGatewayProfileId  = SimTools::readBytearraySettingsValue(settings, CHIRPSTACK_SECTION, "gatewayProfileId");

    std::ifstream file("/proc/self/status");
    std::string line;
    mIsDebuggerAttached = false;
    while (std::getline(file, line)) {
        if (line.find("TracerPid:") != std::string::npos) {
            mIsDebuggerAttached = line != "TracerPid:\t0";
            break;
        }
    }
}

QString SimTools::profileId(LoraDevSim::Profile profile) {

    switch( profile )
    {
    case LoraDevSim::Profile::None :
        Q_ASSERT(0);
        break;
    case LoraDevSim::Profile::Bolus: return mBolusProfileId;
    case LoraDevSim::Profile::Collar: return mCollarProfileId;
    }

    return "";
}


#define KiB 1024ULL
#define MiB (KiB*KiB)
#define GiB (KiB*MiB)
#define TiB (KiB*GiB)

QString SimTools::bytes2str(quint64 val)
{
    qreal result;
    qreal div;
    QString suffix;

    if( val > TiB ) {
        suffix = "TiB";
        div = static_cast<qreal>(TiB);
    } else  if( val > GiB ) {
        suffix = "GiB";
        div = static_cast<qreal>(GiB);
    } else if( val > MiB ) {
        suffix = "MiB";
        div = static_cast<qreal>(MiB);
    } else if( val > KiB ) {
        suffix = "KiB";
        div = static_cast<qreal>(KiB);
    } else  {
        suffix = "B";
        div = 1;
    }

    result = static_cast<qreal>(val) / div;

    return QString("%1 %2").arg(result, 0, 'f', 1).arg(suffix);
}

#include <QTextEdit>

QString SimTools::textEditAnsi(QTextEdit *edit, const QString &txt)
{
    QString text = txt;
    text.replace("\\n", "\n");
    text.replace("\\r", "\r");
    text.replace("\\t", "\t");

    QString chunk;
    QString stripped;

    // 1. Optional: Convert literal "\uXXXX" strings into actual Unicode characters
    // (Skip this if your strings are already decoded UTF-8/QStrings)
    static const QRegularExpression unicodeRegex(R"(\\u([0-9a-fA-F]{4}))");
    QRegularExpressionMatchIterator uIt = unicodeRegex.globalMatch(text);
    // Replace backwards so indices stay valid
    QList<QRegularExpressionMatch> matches;
    while (uIt.hasNext()) matches.append(uIt.next());
    for (int i = matches.size() - 1; i >= 0; --i) {
        bool ok;
        ushort code = matches[i].captured(1).toUShort(&ok, 16);
        if (ok) {
            text.replace(matches[i].capturedStart(), 6, QChar(code));
        }
    }

    // 2. Parse ANSI escape sequences: ESC [ <codes> m
    static const QRegularExpression ansiRegex(R"(\x1b\[([0-9;]*)m)");

    QTextCursor cursor = edit->textCursor();
    cursor.movePosition(QTextCursor::End);

    QTextCharFormat defaultFormat;
    defaultFormat.setForeground(Qt::white); // Adjust to match your QTextEdit theme
    QTextCharFormat currentFormat = defaultFormat;

    int lastPos = 0;
    QRegularExpressionMatchIterator it = ansiRegex.globalMatch(text);

    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();

        // Insert plain text before this escape code using current format
        if (match.capturedStart() > lastPos) {
            QString chunk = text.mid(lastPos, match.capturedStart() - lastPos);
            cursor.insertText(chunk, currentFormat);
            stripped.append(chunk);
        }

        // Process semicolon-separated parameters (e.g., "1;31" or "38;2;255;0;0")
        QStringList codes = match.captured(1).split(';', Qt::SkipEmptyParts);
        if (codes.isEmpty()) codes << "0"; // \x1b[m acts as reset

        for (int i = 0; i < codes.size(); ++i) {
            int code = codes[i].toInt();

            if (code == 0) {
                currentFormat = defaultFormat; // Reset all
            } else if (code == 1) {
                currentFormat.setFontWeight(QFont::Bold);
            } else if (code == 3) {
                currentFormat.setFontItalic(true);
            } else if (code == 4) {
                currentFormat.setFontUnderline(true);
            } else if (code >= 30 && code <= 37) {
                // Standard Foreground Colors
                static const QColor colors[] = {
                    Qt::black, Qt::darkRed, Qt::darkGreen, Qt::darkYellow,
                    Qt::darkBlue, Qt::darkMagenta, Qt::darkCyan, Qt::lightGray
                };
                currentFormat.setForeground(colors[code - 30]);
            } else if (code >= 90 && code <= 97) {
                // Bright Foreground Colors
                static const QColor brightColors[] = {
                    Qt::darkGray, Qt::red, Qt::green, Qt::yellow,
                    Qt::blue, Qt::magenta, Qt::cyan, Qt::white
                };
                currentFormat.setForeground(brightColors[code - 90]);
            } else if (code == 39) {
                currentFormat.setForeground(defaultFormat.foreground());
            } else if (code == 38 && i + 4 < codes.size() && codes[i + 1].toInt() == 2) {
                // TrueColor RGB: 38;2;R;G;B
                int r = codes[i + 2].toInt();
                int g = codes[i + 3].toInt();
                int b = codes[i + 4].toInt();
                currentFormat.setForeground(QColor(r, g, b));
                i += 4;
            }
        }

        lastPos = match.capturedEnd();
    }

    // Insert any remaining text after the last escape code
    if (lastPos < text.length()) {
        chunk = text.mid(lastPos);
        cursor.insertText(chunk, currentFormat);
        stripped.append(chunk);
    }

    edit->setTextCursor(cursor);

    return stripped;
}

bool SimTools::textEditJump(QTextEdit* edit, int blockNumber)
{
    QTextBlock block = edit->document()->findBlockByNumber(blockNumber);
    if (!block.isValid()) {
        return false;
    }
    QTextCursor cursor(block);
    edit->setTextCursor(cursor);
    edit->ensureCursorVisible();
    return true;
}

