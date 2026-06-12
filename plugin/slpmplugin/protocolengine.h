#pragma once

#include "protocolmodel.h"

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QSet>
#include <QString>

// One decoded field from a DecodedFrame.
struct DecodedField {
    QString name;
    QString label;
    QString type;
    QString displayValue;    // rendered string for scalar fields
    int     rawIntValue = 0; // raw integer (enum / uint / hex / bitmask)

    QColor  color;
    QString highlight;       // "" | "normal" | "warning" | "error"
    bool    hidden     = false;

    // compareWith result (only set when the FieldDef has compareWith)
    QString changeDirection; // "wakeup" | "sleep" | "nochange" | ""
    QString changeLabel;     // e.g. "NM_STATE_BUS_SLEEP(1) → NM_STATE_NORMAL_OPERATION(4)"

    // enum_array specific
    QList<QPair<QString, QString>> arrayItems; // {networkLabel, displayValue}
    QString display;                           // "grid" | "list"
};

// One decoded DLT frame, ready for display.
struct DecodedFrame {
    int        msgIndex   = -1;
    QString    timestamp;
    QString    ecuId;
    QString    appId;
    QString    contextId;
    QByteArray rawPayload;
    bool       validLength = true;
    bool       matched     = false; // false → no protocol matched CtxId; shows raw HEX

    QString    protocolName;

    QList<DecodedField> fields;
    QString    summary;       // rendered shortTemplate  → row-list "解码摘要" column
    QString    detailHeader;  // rendered summaryTemplate → detail-panel header
};

// Loads protocol JSON files, resolves inheritance and ref://, and decodes DLT payloads.
class ProtocolEngine {
public:
    // Scan directory for *.json, build the resolved protocol table.
    // Safe to call multiple times; clears and reloads on each call.
    void loadProtocols(const QString &directory);

    // Returns a pointer to the matched ProtocolDef, or nullptr.
    const ProtocolDef *match(const QString &appId, const QString &contextId) const;

    // True if any loaded protocol has this AppId (used for frame-level pre-filtering).
    bool hasAppId(const QString &appId) const;

    // Decode one DLT message payload into a DecodedFrame.
    DecodedFrame decode(int           msgIndex,
                        const QString &ts,
                        const QString &ecuId,
                        const QString &appId,
                        const QString &contextId,
                        const QByteArray &payload) const;

    QList<ProtocolDef> allProtocols() const { return m_resolved.values(); }

private:
    bool        loadFile(const QString &path);
    ProtocolDef parseJson(const QJsonObject &root);
    bool        resolveInheritance(ProtocolDef &proto, QStringList chain);
    void        resolveRefs(ProtocolDef &proto);

    DecodedField decodeField(const FieldDef &fd, const QByteArray &payload) const;
    void         applyCompareWith(QList<DecodedField> &dfs, const ProtocolDef &proto) const;
    QString      renderTemplate(const QString &tmpl, const QList<DecodedField> &dfs) const;

    // Helpers
    static QString enumDisplayValue(const QMap<int, QString> &enums, int value);
    static bool    matchArrow(const CompareArrow &arrow, int refVal, int curVal);
    static QColor  pickColor(const QMap<QString, QColor> &map, int rawVal);
    static QString pickHighlight(const QMap<QString, QString> &map, int rawVal);

    QMap<QString, ProtocolDef> m_raw;      // name → unresolved (loaded from JSON)
    QMap<QString, ProtocolDef> m_resolved; // name → fully resolved
    QMap<QString, QString>     m_keyToName;  // "APPID:CTXID" → name
    QSet<QString>              m_knownAppIds;
};
