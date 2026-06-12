#include "protocolengine.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

#include <algorithm>

// ─── Static helpers ───────────────────────────────────────────────────────────

QString ProtocolEngine::enumDisplayValue(const QMap<int, QString> &enums, int value)
{
    auto it = enums.find(value);
    return (it != enums.end()) ? QString("%1(%2)").arg(it.value()).arg(value)
                               : QString("Unknown(%1)").arg(value);
}

bool ProtocolEngine::matchArrow(const CompareArrow &arrow, int refVal, int curVal)
{
    bool fromOk = arrow.fromWildcard || arrow.from.contains(refVal);
    if (!fromOk) return false;
    if (arrow.toEqual) return curVal == refVal;
    return arrow.to.contains(curVal);
}

QColor ProtocolEngine::pickColor(const QMap<QString, QColor> &map, int rawVal)
{
    QString key = QString::number(rawVal);
    if (map.contains(key)) return map[key];
    if (map.contains("*")) return map["*"];
    return {};
}

QString ProtocolEngine::pickHighlight(const QMap<QString, QString> &map, int rawVal)
{
    QString key = QString::number(rawVal);
    if (map.contains(key)) return map[key];
    if (map.contains("*")) return map["*"];
    return {};
}

// ─── JSON parsing ─────────────────────────────────────────────────────────────

static CompareArrow parseArrow(const QJsonObject &obj, const QString &key)
{
    CompareArrow arrow;
    auto fromVal = obj[key].toObject()["from"];
    auto toVal   = obj[key].toObject()["to"];

    if (fromVal.isString() && fromVal.toString() == "*") {
        arrow.fromWildcard = true;
    } else if (fromVal.isArray()) {
        for (const auto &v : fromVal.toArray())
            arrow.from.append(v.toInt());
    } else if (fromVal.isDouble()) {
        arrow.from.append(fromVal.toInt());
    }

    if (toVal.isString() && toVal.toString() == "=") {
        arrow.toEqual = true;
    } else if (toVal.isArray()) {
        for (const auto &v : toVal.toArray())
            arrow.to.append(v.toInt());
    } else if (toVal.isDouble()) {
        arrow.to.append(toVal.toInt());
    }
    return arrow;
}

static QMap<int, QString> parseEnums(const QJsonObject &obj)
{
    QMap<int, QString> result;
    for (auto it = obj.begin(); it != obj.end(); ++it)
        result.insert(it.key().toInt(), it.value().toString());
    return result;
}

static QMap<QString, QColor> parseColorMap(const QJsonObject &obj)
{
    QMap<QString, QColor> result;
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        QColor c(it.value().toString());
        if (c.isValid())
            result.insert(it.key(), c);
        else
            qWarning() << "ProtocolEngine: invalid color" << it.value().toString();
    }
    return result;
}

static QMap<QString, QString> parseHighlightMap(const QJsonObject &obj)
{
    QMap<QString, QString> result;
    for (auto it = obj.begin(); it != obj.end(); ++it)
        result.insert(it.key(), it.value().toString());
    return result;
}

ProtocolDef ProtocolEngine::parseJson(const QJsonObject &root)
{
    ProtocolDef def;

    auto proto       = root["protocol"].toObject();
    def.name         = proto["name"].toString();
    def.description  = proto["description"].toString();
    def.appId        = proto["appId"].toString().trimmed();
    def.contextId    = proto["contextId"].toString().trimmed();
    def.payloadLength = proto["payloadLength"].toInt();
    def.validateLength = proto.value("validateLength").toBool(true);
    def.extends      = proto.value("extends").toString();

    for (const auto &fv : root["fields"].toArray()) {
        auto fo = fv.toObject();
        FieldDef fd;
        fd.offset     = fo["offset"].toInt();
        fd.name       = fo["name"].toString();
        fd.label      = fo.value("label").toString(fd.name);
        fd.type       = fo["type"].toString();
        fd.length     = fo.value("length").toInt(1);
        fd.endianness = fo.value("endianness").toString("big");
        fd.hidden     = fo.value("hidden").toBool(false);
        fd.display    = fo.value("display").toString("list");

        auto enumsVal = fo["enums"];
        if (enumsVal.isObject()) {
            fd.enums = parseEnums(enumsVal.toObject());
        } else if (enumsVal.isString()) {
            fd.enumsRef = enumsVal.toString(); // "ref://N" — resolved later
        }

        if (fo.contains("compareWith")) {
            auto cw = fo["compareWith"].toObject();
            CompareWithDef cwd;
            cwd.fieldOffset = cw["field"].toInt(-1);
            if (cw.contains("arrows")) {
                auto arrows = cw["arrows"].toObject();
                if (arrows.contains("wakeup"))
                    cwd.wakeup   = parseArrow(arrows, "wakeup");
                if (arrows.contains("sleep"))
                    cwd.sleep    = parseArrow(arrows, "sleep");
                if (arrows.contains("nochange"))
                    cwd.nochange = parseArrow(arrows, "nochange");
            }
            fd.compareWith = cwd;
        }

        if (fo.contains("color"))     fd.colorMap     = parseColorMap(fo["color"].toObject());
        if (fo.contains("highlight")) fd.highlightMap = parseHighlightMap(fo["highlight"].toObject());

        if (fo.contains("networkLabels"))
            for (const auto &lv : fo["networkLabels"].toArray())
                fd.networkLabels.append(lv.toString());

        def.fields.append(fd);
    }

    // Keep fields sorted by offset
    std::sort(def.fields.begin(), def.fields.end(),
              [](const FieldDef &a, const FieldDef &b) { return a.offset < b.offset; });

    if (root.contains("summary")) {
        auto sum          = root["summary"].toObject();
        def.summaryTemplate = sum.value("template").toString();
        def.shortTemplate   = sum.value("shortTemplate").toString();
    }

    return def;
}

bool ProtocolEngine::loadFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        qWarning() << "ProtocolEngine: cannot open" << path;
        return false;
    }

    QJsonParseError err;
    auto doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError) {
        qWarning() << "ProtocolEngine: JSON error in" << path << ":" << err.errorString();
        return false;
    }

    auto root = doc.object();
    if (!root.contains("protocol") || !root["protocol"].isObject()) {
        qWarning() << "ProtocolEngine: missing 'protocol' object in" << path;
        return false;
    }

    ProtocolDef def = parseJson(root);
    if (def.name.isEmpty()) {
        qWarning() << "ProtocolEngine: empty protocol name in" << path;
        return false;
    }

    m_raw[def.name] = def;
    return true;
}

// Recursively merge parent fields into proto.  chain tracks names for cycle detection.
bool ProtocolEngine::resolveInheritance(ProtocolDef &proto, QStringList chain)
{
    if (proto.extends.isEmpty()) return true;

    if (chain.contains(proto.name)) {
        qWarning() << "ProtocolEngine: circular inheritance detected:" << chain << proto.name;
        return false;
    }
    if (!m_raw.contains(proto.extends)) {
        qWarning() << "ProtocolEngine: parent protocol not found:" << proto.extends
                   << "(needed by" << proto.name << ")";
        return false;
    }

    chain.append(proto.name);

    // Recursively build a fully resolved copy of the parent
    ProtocolDef parent = m_raw[proto.extends];
    if (!resolveInheritance(parent, chain)) return false;

    // Merge: parent fields as base, child fields override by offset
    QMap<int, FieldDef> merged;
    for (const auto &fd : parent.fields) merged[fd.offset] = fd;
    for (const auto &fd : proto.fields)  merged[fd.offset] = fd;

    proto.fields.clear();
    for (auto it = merged.begin(); it != merged.end(); ++it)
        proto.fields.append(it.value());

    // summary is NOT inherited — proto keeps its own (or empty)
    return true;
}

// Resolve all "ref://N" enums references within a protocol.
void ProtocolEngine::resolveRefs(ProtocolDef &proto)
{
    // Build offset → field-index table
    QMap<int, int> offsetToIdx;
    for (int i = 0; i < proto.fields.size(); i++)
        offsetToIdx[proto.fields[i].offset] = i;

    for (auto &fd : proto.fields) {
        if (!fd.enumsRef.startsWith("ref://")) continue;
        bool ok   = false;
        int  refOff = fd.enumsRef.mid(6).toInt(&ok);
        if (!ok || !offsetToIdx.contains(refOff)) {
            qWarning() << "ProtocolEngine: cannot resolve" << fd.enumsRef
                       << "in protocol" << proto.name;
            continue;
        }
        fd.enums = proto.fields[offsetToIdx[refOff]].enums;
        fd.enumsRef.clear();
    }
}

// ─── Public API ───────────────────────────────────────────────────────────────

void ProtocolEngine::loadProtocols(const QString &directory)
{
    m_raw.clear();
    m_resolved.clear();
    m_keyToName.clear();
    m_knownAppIds.clear();

    QDir dir(directory);
    if (!dir.exists()) {
        qWarning() << "ProtocolEngine: protocols directory not found:" << directory;
        return;
    }

    for (const auto &entry : dir.entryInfoList({"*.json"}, QDir::Files))
        loadFile(entry.absoluteFilePath());

    for (const auto &name : m_raw.keys()) {
        ProtocolDef resolved = m_raw[name];
        QStringList chain;
        if (!resolveInheritance(resolved, chain)) continue;
        resolveRefs(resolved);

        m_resolved[resolved.name] = resolved;

        if (!resolved.appId.isEmpty()) {
            m_knownAppIds.insert(resolved.appId);
            m_keyToName[resolved.appId + ":" + resolved.contextId] = resolved.name;
        }
    }

    qDebug() << "ProtocolEngine: loaded" << m_resolved.size() << "protocol(s) from" << directory;
}

const ProtocolDef *ProtocolEngine::match(const QString &appId, const QString &contextId) const
{
    auto it = m_keyToName.find(appId + ":" + contextId);
    if (it == m_keyToName.end()) return nullptr;
    auto it2 = m_resolved.find(it.value());
    return (it2 != m_resolved.end()) ? &it2.value() : nullptr;
}

bool ProtocolEngine::hasAppId(const QString &appId) const
{
    return m_knownAppIds.contains(appId);
}

// ─── Decode ───────────────────────────────────────────────────────────────────

DecodedFrame ProtocolEngine::decode(int           msgIndex,
                                    const QString &ts,
                                    const QString &ecuId,
                                    const QString &appId,
                                    const QString &contextId,
                                    const QByteArray &payload) const
{
    DecodedFrame frame;
    frame.msgIndex   = msgIndex;
    frame.timestamp  = ts;
    frame.ecuId      = ecuId;
    frame.appId      = appId;
    frame.contextId  = contextId;
    frame.rawPayload = payload;

    const ProtocolDef *proto = match(appId, contextId);
    if (!proto) {
        // Unmatched frame — pass through as raw HEX
        frame.matched     = false;
        frame.protocolName.clear();
        frame.validLength = true;
        frame.summary     = QString("[%1:%2] %3")
            .arg(appId, contextId,
                 QString(payload.toHex(' ')).toUpper().left(47) + "…");
        return frame;
    }

    frame.matched      = true;
    frame.protocolName = proto->name;
    frame.validLength  = !proto->validateLength || (payload.size() >= proto->payloadLength);

    for (const auto &fd : proto->fields)
        frame.fields.append(decodeField(fd, payload));

    applyCompareWith(frame.fields, *proto);

    frame.summary      = renderTemplate(proto->shortTemplate,    frame.fields);
    frame.detailHeader = renderTemplate(proto->summaryTemplate,  frame.fields);

    return frame;
}

DecodedField ProtocolEngine::decodeField(const FieldDef &fd, const QByteArray &payload) const
{
    DecodedField df;
    df.name    = fd.name;
    df.label   = fd.label;
    df.type    = fd.type;
    df.hidden  = fd.hidden;
    df.display = fd.display;

    const int plen = payload.size();
    const auto *b  = reinterpret_cast<const uint8_t *>(payload.constData());
    auto safeGet   = [&](int off) -> int {
        return (off >= 0 && off < plen) ? static_cast<int>(b[off]) : 0;
    };

    if (fd.type == "enum") {
        int v           = safeGet(fd.offset);
        df.rawIntValue  = v;
        df.displayValue = enumDisplayValue(fd.enums, v);

    } else if (fd.type == "enum_array") {
        for (int i = 0; i < fd.length; i++) {
            int v        = safeGet(fd.offset + i);
            QString label = (i < fd.networkLabels.size()) ? fd.networkLabels[i]
                                                           : QString("[%1]").arg(i);
            df.arrayItems.append({label, enumDisplayValue(fd.enums, v)});
        }

    } else if (fd.type == "uint8") {
        int v           = safeGet(fd.offset);
        df.rawIntValue  = v;
        df.displayValue = QString::number(v);

    } else if (fd.type == "uint16") {
        int a = safeGet(fd.offset), b2 = safeGet(fd.offset + 1);
        int v = (fd.endianness == "little") ? (b2 << 8 | a) : (a << 8 | b2);
        df.rawIntValue  = v;
        df.displayValue = QString::number(v);

    } else if (fd.type == "uint32") {
        uint32_t v = 0;
        if (fd.endianness == "little")
            for (int i = 0; i < 4; i++) v |= static_cast<uint32_t>(safeGet(fd.offset + i)) << (i * 8);
        else
            for (int i = 0; i < 4; i++) v = (v << 8) | static_cast<uint32_t>(safeGet(fd.offset + i));
        df.rawIntValue  = static_cast<int>(v);
        df.displayValue = QString::number(v);

    } else if (fd.type == "hex") {
        int v           = safeGet(fd.offset);
        df.rawIntValue  = v;
        df.displayValue = QString("0x%1").arg(v, 2, 16, QChar('0')).toUpper();

    } else if (fd.type == "bitmask") {
        int v = 0;
        for (int i = 0; i < fd.length; i++)
            v |= safeGet(fd.offset + i) << (i * 8);
        df.rawIntValue = v;
        QStringList bits;
        for (auto it = fd.enums.begin(); it != fd.enums.end(); ++it)
            if (v & (1 << it.key())) bits.append(it.value());
        df.displayValue = bits.isEmpty() ? "0x00" : bits.join(", ");

    } else if (fd.type == "string") {
        QString s;
        for (int i = 0; i < fd.length; i++) {
            char c = (fd.offset + i < plen) ? static_cast<char>(b[fd.offset + i]) : '\0';
            s += (c >= 0x20 && c < 0x7f) ? c : '.';
        }
        df.displayValue = s;
    }

    df.color     = pickColor(fd.colorMap, df.rawIntValue);
    df.highlight = pickHighlight(fd.highlightMap, df.rawIntValue);
    return df;
}

void ProtocolEngine::applyCompareWith(QList<DecodedField> &dfs, const ProtocolDef &proto) const
{
    // Build offset → decoded-field-index map
    QMap<int, int> offToIdx;
    for (int i = 0; i < proto.fields.size(); i++)
        offToIdx[proto.fields[i].offset] = i;

    for (int i = 0; i < proto.fields.size(); i++) {
        const FieldDef &fd = proto.fields[i];
        if (!fd.compareWith.has_value()) continue;

        const CompareWithDef &cwd = fd.compareWith.value();
        if (!offToIdx.contains(cwd.fieldOffset)) continue;

        int refIdx  = offToIdx[cwd.fieldOffset];
        int curVal  = dfs[i].rawIntValue;
        int refVal  = dfs[refIdx].rawIntValue;

        QString dir;
        if      (matchArrow(cwd.wakeup,   refVal, curVal)) dir = "wakeup";
        else if (matchArrow(cwd.sleep,    refVal, curVal)) dir = "sleep";
        else if (matchArrow(cwd.nochange, refVal, curVal)) dir = "nochange";

        dfs[i].changeDirection = dir;
        if (dir == "wakeup" || dir == "sleep") {
            dfs[i].changeLabel = QString("%1 → %2")
                .arg(enumDisplayValue(fd.enums, refVal))
                .arg(enumDisplayValue(fd.enums, curVal));
        } else if (dir == "nochange") {
            dfs[i].changeLabel = "➡ 无变化";
        }
    }
}

QString ProtocolEngine::renderTemplate(const QString &tmpl, const QList<DecodedField> &dfs) const
{
    if (tmpl.isEmpty()) return {};
    QString result = tmpl;
    for (const auto &df : dfs)
        result.replace("{" + df.name + "}", df.displayValue);
    return result;
}
