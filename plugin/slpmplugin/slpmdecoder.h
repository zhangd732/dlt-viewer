#pragma once
#include <QByteArray>
#include <QString>
#include <cstdint>

struct SlpmFrame {
    int        msgIndex     = -1;
    QString    timestamp;
    QString    ecuId;
    QByteArray rawPayload;
    bool       validLength  = false;

    uint8_t    canNmState     = 0;
    uint8_t    lastCanNmState = 0;
    uint8_t    localWakeSrc   = 0;
    uint8_t    nmWakeType     = 0;
    uint8_t    localKeepType  = 0;
    uint8_t    wakeUpSource   = 0;
    uint8_t    ecuMainState   = 0;
    uint8_t    comState[8]    = {};
};

namespace SlpmDecoder {
    bool    decode(const QByteArray &raw15, SlpmFrame &out);
    QString canNmStateName(uint8_t v);
    QString localWakeSrcName(uint8_t v);
    QString nmWakeTypeName(uint8_t v);
    QString localKeepTypeName(uint8_t v);
    QString wakeUpSourceName(uint8_t v);
    QString ecuMainStateName(uint8_t v);
    QString comStateName(uint8_t v);
    QString comNetName(int idx);
    QString buildSummary(const SlpmFrame &f);
    QString buildDetail(const SlpmFrame &f);
}
