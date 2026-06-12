#pragma once

#include <QColor>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include <optional>

// Represents one branch condition in a compareWith arrow (wakeup / sleep / nochange).
// Semantics: reference-field value must satisfy "from", current-field value must satisfy "to".
struct CompareArrow {
    bool       fromWildcard = false; // true when JSON specifies "*"
    QList<int> from;                 // reference-field values to match
    bool       toEqual      = false; // true when JSON specifies "=" (cur == ref)
    QList<int> to;                   // current-field values to match
};

// Describes which other field to compare against and how to classify the transition.
struct CompareWithDef {
    int          fieldOffset = -1; // byte-offset of the "previous value" reference field
    CompareArrow wakeup;
    CompareArrow sleep;
    CompareArrow nochange;
};

// Definition of one payload field parsed from the JSON "fields" array.
struct FieldDef {
    int     offset     = 0;
    QString name;                // unique identifier, used in template substitution {Name}
    QString label;               // human-readable label shown in the detail panel
    QString type;                // enum|enum_array|uint8|uint16|uint32|hex|bitmask|string
    int     length     = 1;      // byte count (required for enum_array / bitmask / string)
    QString enumsRef;            // "ref://N" string before resolution; empty once resolved
    QMap<int, QString>   enums;  // integer value → display name
    QString endianness = "big";  // "big" | "little" (uint16 / uint32 only)
    bool    hidden     = false;  // if true, field is omitted from the detail panel

    std::optional<CompareWithDef> compareWith;

    // color: keys are raw integer values as strings (e.g. "4") or "*" for default
    QMap<QString, QColor>  colorMap;
    // highlight: same key format; values are "normal" | "warning" | "error"
    QMap<QString, QString> highlightMap;

    QStringList networkLabels; // one per byte in enum_array
    QString display = "list";  // "grid" | "list"  (enum_array only)
};

// Complete protocol definition, fully resolved (inheritance merged, refs substituted).
struct ProtocolDef {
    QString name;
    QString description;
    QString appId;
    QString contextId;
    int     payloadLength  = 0;
    bool    validateLength = true;
    QString extends;              // raw "extends" value from JSON (used during loading only)

    QList<FieldDef> fields;       // sorted ascending by offset

    QString summaryTemplate;  // rich template for the detail-panel header line
    QString shortTemplate;    // concise template for the row-list "解码摘要" column
};
