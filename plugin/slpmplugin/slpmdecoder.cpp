#include "slpmdecoder.h"
#include <QMap>

static QString named(const QMap<uint8_t, QString> &m, uint8_t v) {
    auto it = m.find(v);
    return (it != m.end()) ? it.value() : QString("Unknown(%1)").arg(v);
}

QString SlpmDecoder::canNmStateName(uint8_t v) {
    static const QMap<uint8_t, QString> m = {
        {0, "NM_STATE_UNINIT"},
        {1, "NM_STATE_BUS_SLEEP"},
        {2, "NM_STATE_PREPARE_BUS_SLEEP"},
        {3, "NM_STATE_READY_SLEEP"},
        {4, "NM_STATE_NORMAL_OPERATION"},
        {5, "NM_STATE_REPEAT_MESSAGE"},
        {6, "NM_STATE_SYNCHRONIZE"},
        {7, "NM_STATE_OFFLINE"},
    };
    return named(m, v);
}

QString SlpmDecoder::localWakeSrcName(uint8_t v) {
    static const QMap<uint8_t, QString> m = {
        {0,  "LocalReq_Unknown"},
        {1,  "LocalReq_VIUMR_BUS"},
        {2,  "LocalReq_KL15"},
        {3,  "LocalReq_RightRearSeatForeAftAdjSw"},
        {4,  "LocalReq_RightRearSeatBackAdjSw"},
        {5,  "LocalReq_RightRearSeatOttomanAdjSw"},
        {6,  "LocalReq_CopilotSeatBackAdjSw"},
        {7,  "LocalReq_CopilotSeatForeAftAdjSw"},
        {8,  "LocalReq_ThirdRowRightSeatForeAftAdjSw"},
        {9,  "LocalReq_LeftPoleHallSensor1"},
        {10, "LocalReq_LeftPoleHallSensor2"},
        {11, "LocalReq_RightPoleHallSensor1"},
        {12, "LocalReq_RightPoleHallSensor2"},
        {13, "LocalReq_SlideDoorRearLatchClaw"},
        {14, "LocalReq_SlideDoorOuterHandleBtn"},
        {15, "LocalReq_RightBPillarDoorOpenBtn"},
        {16, "LocalReq_RightBPillarDoorCloseBtn"},
        {17, "LocalReq_LatchTongueSwitch"},
        {18, "LocalReq_ClawSwitch"},
        {19, "LocalReq_InsideTailgateLockSw"},
        {20, "LocalReq_ExternalTailgateUnlockSw"},
        {21, "LocalReq_RightFrontDoorMicroSw"},
        {22, "LocalReq_AL_LIN1"},
        {23, "LocalReq_AL_LIN2"},
        {24, "LocalReq_VIUMR_LIN1"},
        {25, "LocalReq_RightRearSeatQuickEntryExit"},
        {26, "LocalReq_ThirdRowLeftSeatForeAftTrunk"},
        {27, "LocalReq_ThirdRowRightSeatForeAftTrunk"},
        {28, "LocalReq_RightRearSeatUnlockSw"},
        {29, "LocalReq_RightSlideDoorLockSignal"},
        {30, "LocalReq_NumberMax"},
    };
    return named(m, v);
}

QString SlpmDecoder::nmWakeTypeName(uint8_t v) {
    static const QMap<uint8_t, QString> m = {
        {0,  "WkNm_Unknown"},
        {1,  "WkNm_KL15"},
        {2,  "WkNm_RightFrontDoorUnlockSw"},
        {3,  "WkNm_RightFrontDoorLockSw"},
        {4,  "WkNm_RightFrontInnerDoorElecSw"},
        {5,  "WkNm_RightRearInnerDoorElecSw"},
        {6,  "WkNm_RightRearSeatForeAftAdjSw"},
        {7,  "WkNm_RightRearSeatReclineAdjSw"},
        {8,  "WkNm_RightRearSeatBackAdjSw"},
        {9,  "WkNm_RightRearSeatHeadrestAdjSw"},
        {10, "WkNm_RightRearSeatOttomanAdjSw"},
        {11, "WkNm_RightRearSeatOttomanExtAdjSw"},
        {12, "WkNm_RightRearSeatZeroGravityOneKey"},
        {13, "WkNm_CopilotSeatUpDownAdjSw"},
        {14, "WkNm_CopilotSeatBossKeyForeAft"},
        {15, "WkNm_CopilotSeatBossKeyBackAngle"},
        {16, "WkNm_CopilotSeatOttomanAdjSw"},
        {17, "WkNm_CopilotSeatBackAdjSw"},
        {18, "WkNm_CopilotSeatForeAftAdjSw"},
        {19, "WkNm_CopilotSeatShoulderWingAdj"},
        {20, "WkNm_ThirdRowRightSeatForeAftAdj"},
        {21, "WkNm_LeftPoleHallSensor1"},
        {22, "WkNm_LeftPoleHallSensor2"},
        {23, "WkNm_RightPoleHallSensor1"},
        {24, "WkNm_RightPoleHallSensor2"},
        {25, "WkNm_RightFrontDoorHandleSw"},
        {26, "WkNm_SlideDoorRearLatchClaw"},
        {27, "WkNm_SlideDoorOuterHandleBtn"},
        {28, "WkNm_RightBPillarDoorOpenBtn"},
        {29, "WkNm_RightBPillarDoorCloseBtn"},
        {30, "WkNm_LatchTongueSwitchSignal"},
        {31, "WkNm_ClawSwitchSignal"},
        {32, "WkNm_InsideTailgateLockSw"},
        {33, "WkNm_ExternalTailgateUnlockSw"},
        {34, "WkNm_DriverSideTailgateUnlockSw"},
        {35, "WkNm_TailgateInnerLockSw"},
        {36, "WkNm_RightFrontDoorMicroSw"},
        {37, "WkNm_RightRearDoorMicroSw"},
        {38, "WkNm_RightRearSeatQuickEntryExit"},
        {39, "WkNm_ThirdRowLeftSeatForeAftTrunk"},
        {40, "WkNm_ThirdRowRightSeatForeAftTrunk"},
        {41, "WkNm_RightRearSeatUnlockSw"},
        {42, "WkNm_RightSlideDoorLockSignal"},
        {43, "WkNm_DiagReq"},
        {44, "WkNm_NumberMax"},
    };
    return named(m, v);
}

QString SlpmDecoder::localKeepTypeName(uint8_t v) {
    if (v == 0)  return "LK_Unknown";
    if (v <= 37) return QString("LK_Switch_%1").arg(v);
    if (v == 38) return "LK_DiagReq";
    if (v == 39) return "LK_SwTypeMax";
    if (v == 40) return "LK_KL15";
    if (v == 41) return "LK_PowerSavingStatus";
    if (v <= 57) return QString("LK_Motor_%1").arg(v);
    return QString("Unknown(%1)").arg(v);
}

QString SlpmDecoder::wakeUpSourceName(uint8_t v) {
    static const QMap<uint8_t, QString> m = {
        {0,  "IoWakeUp_Unknown"},
        {1,  "IoWakeUp_CAN1"},
        {2,  "IoWakeUp_CAN2"},
        {3,  "IoWakeUp_CAN3"},
        {4,  "IoWakeUp_CAN4"},
        {5,  "IoWakeUp_CAN5"},
        {6,  "IoWakeUp_CAN6"},
        {7,  "IoWakeUp_LIN1"},
        {8,  "IoWakeUp_LIN2"},
        {9,  "IoWakeUp_LIN3"},
        {10, "IoWakeUp_LIN4"},
        {11, "IoWakeUp_LIN5"},
        {12, "IoWakeUp_LIN6"},
        {13, "IoWakeUp_ETH1"},
        {14, "IoWakeUp_SBC"},
        {15, "IoWakeUp_BYPASS_1"},
        {16, "IoWakeUp_BYPASS_2"},
        {17, "IoWakeUp_89834"},
        {18, "IoWakeUp_SPINDLE"},
        {19, "IoWakeUp_Other"},
        {20, "IoWakeUp_NumberMax"},
    };
    if (v >= 21) return QString("IoWakeUp_12400Ch_%1").arg(v - 21);
    return named(m, v);
}

QString SlpmDecoder::ecuMainStateName(uint8_t v) {
    static const QMap<uint8_t, QString> m = {
        {0, "EcuLocal_InitMode"},
        {1, "EcuLocal_SleepMode"},
        {2, "EcuLocal_ReadySleepMode"},
        {3, "EcuLocal_WakeMode"},
    };
    return named(m, v);
}

QString SlpmDecoder::comStateName(uint8_t v) {
    static const QMap<uint8_t, QString> m = {
        {0, "Sleep"},
        {1, "Wake"},
        {2, "PreSleep"},
        {3, "WaitSleep"},
    };
    return named(m, v);
}

QString SlpmDecoder::comNetName(int idx) {
    static const char *names[] = {
        "CAN(VIUBUS)", "ETH_SYN", "ETH_DCM", "LIN1",
        "LIN2",        "LIN3",    "ETH_DLT", "ETH_VLAN2"
    };
    if (idx >= 0 && idx < 8) return names[idx];
    return QString("Com[%1]").arg(idx);
}

bool SlpmDecoder::decode(const QByteArray &raw, SlpmFrame &out) {
    if (raw.size() < 15) return false;
    const auto *b = reinterpret_cast<const uint8_t *>(raw.constData());
    out.canNmState     = b[0];
    out.lastCanNmState = b[1];
    out.localWakeSrc   = b[2];
    out.nmWakeType     = b[3];
    out.localKeepType  = b[4];
    out.wakeUpSource   = b[5];
    out.ecuMainState   = b[6];
    for (int i = 0; i < 8; i++) out.comState[i] = b[7 + i];
    return true;
}

QString SlpmDecoder::buildSummary(const SlpmFrame &f) {
    if (!f.validLength)
        return QString("[异常帧 len=%1]").arg(f.rawPayload.size());

    QString s;

    if (f.canNmState != f.lastCanNmState) {
        bool toWake  = (f.canNmState == 4);
        bool toSleep = (f.canNmState == 1 || f.canNmState == 2);
        if (toWake)       s += "CAN唤醒 ";
        else if (toSleep) s += "CAN休眠 ";
        else              s += "CAN变化 ";
    }

    switch (f.ecuMainState) {
        case 0: s += "ECU:Init ";      break;
        case 1: s += "ECU:Sleep ";     break;
        case 2: s += "ECU:ReadySleep "; break;
        case 3: s += "ECU:Wake ";      break;
        default: s += QString("ECU:%1 ").arg(f.ecuMainState);
    }

    if (f.wakeUpSource != 0)
        s += QString("WkSrc:%1 ").arg(wakeUpSourceName(f.wakeUpSource));

    if (f.localKeepType != 0)
        s += QString("[Keep:%1]").arg(localKeepTypeName(f.localKeepType));

    return s.trimmed();
}

QString SlpmDecoder::buildDetail(const SlpmFrame &f) {
    if (!f.validLength) {
        return QString(
            "<p style='color:gray'><b>异常帧</b> — Payload 长度 %1 字节，期望 15 字节</p>"
            "<p>原始数据: <tt>%2</tt></p>")
            .arg(f.rawPayload.size())
            .arg(QString(f.rawPayload.toHex(' ')).toUpper());
    }

    QString transStr;
    if (f.canNmState == f.lastCanNmState) {
        transStr = "<font color='#888888'>&#x27A1; 无变化</font>";
    } else {
        bool toWake  = (f.canNmState == 4);
        bool toSleep = (f.canNmState == 1 || f.canNmState == 2);
        QString arrow = QString("%1 &#x2192; %2")
            .arg(canNmStateName(f.lastCanNmState))
            .arg(canNmStateName(f.canNmState));
        if (toWake)
            transStr = QString("<font color='#28a745'><b>&#x26A1; 唤醒: %1</b></font>").arg(arrow);
        else if (toSleep)
            transStr = QString("<font color='#0d6efd'><b>&#x1F319; 休眠: %1</b></font>").arg(arrow);
        else
            transStr = QString("<font color='#ffc107'><b>&#x1F504; 变化: %1</b></font>").arg(arrow);
    }

    QString html;
    html += "<table cellpadding='2'>";

    // CAN NM State
    html += "<tr><td colspan='2'><b>CAN NM 状态</b></td></tr>";
    html += QString("<tr><td>&nbsp;&nbsp;当前:</td><td><b>%1</b> (%2)</td></tr>")
        .arg(canNmStateName(f.canNmState)).arg(f.canNmState);
    html += QString("<tr><td>&nbsp;&nbsp;上次:</td><td>%1 (%2)</td></tr>")
        .arg(canNmStateName(f.lastCanNmState)).arg(f.lastCanNmState);
    html += QString("<tr><td>&nbsp;&nbsp;变化:</td><td>%1</td></tr>").arg(transStr);
    html += "<tr><td colspan='2'><hr></td></tr>";

    // Wake / Keep
    html += "<tr><td colspan='2'><b>唤醒 / 保持信息</b></td></tr>";
    html += QString("<tr><td>&nbsp;&nbsp;本地唤醒源:</td><td>%1 (%2)</td></tr>")
        .arg(localWakeSrcName(f.localWakeSrc)).arg(f.localWakeSrc);
    html += QString("<tr><td>&nbsp;&nbsp;NM唤醒类型:</td><td>%1 (%2)</td></tr>")
        .arg(nmWakeTypeName(f.nmWakeType)).arg(f.nmWakeType);

    QString keepStr = QString("%1 (%2)").arg(localKeepTypeName(f.localKeepType)).arg(f.localKeepType);
    if (f.localKeepType != 0)
        keepStr = QString("<font color='#dc3545'><b>&#x26A0; %1</b></font>").arg(keepStr);
    html += QString("<tr><td>&nbsp;&nbsp;本地保持源:</td><td>%1</td></tr>").arg(keepStr);
    html += QString("<tr><td>&nbsp;&nbsp;IO唤醒源:</td><td>%1 (%2)</td></tr>")
        .arg(wakeUpSourceName(f.wakeUpSource)).arg(f.wakeUpSource);
    html += "<tr><td colspan='2'><hr></td></tr>";

    // ECU Main State
    QString ecuColor;
    switch (f.ecuMainState) {
        case 3:  ecuColor = "#28a745"; break;
        case 1:  ecuColor = "#0d6efd"; break;
        case 2:  ecuColor = "#e6a817"; break;
        default: ecuColor = "#333333";
    }
    html += QString(
        "<tr><td colspan='2'><b>ECU 主状态:</b> "
        "<font color='%1'><b>%2 (%3)</b></font></td></tr>")
        .arg(ecuColor)
        .arg(ecuMainStateName(f.ecuMainState))
        .arg(f.ecuMainState);
    html += "<tr><td colspan='2'><hr></td></tr>";

    // Com Network States (2x4 grid)
    html += "<tr><td colspan='2'><b>Com 网络状态</b></td></tr>";
    html += "<tr><td colspan='2'>";
    html += "<table border='1' cellpadding='4' cellspacing='0'>";
    for (int row = 0; row < 2; row++) {
        html += "<tr>";
        for (int col = 0; col < 4; col++) {
            int idx = row * 4 + col;
            uint8_t st = f.comState[idx];
            QString bg, fg;
            switch (st) {
                case 1: bg = "#d4edda"; fg = "#155724"; break;  // Wake - green
                case 2: bg = "#fff3cd"; fg = "#856404"; break;  // PreSleep - yellow
                case 3: bg = "#fff3cd"; fg = "#856404"; break;  // WaitSleep - yellow
                default: bg = "#e2eafc"; fg = "#6c757d"; break; // Sleep - light blue/gray
            }
            html += QString("<td bgcolor='%1'><font color='%2'><b>%3</b><br>%4</font></td>")
                .arg(bg).arg(fg)
                .arg(comNetName(idx))
                .arg(comStateName(st));
        }
        html += "</tr>";
    }
    html += "</table>";
    html += "</td></tr>";
    html += "<tr><td colspan='2'><hr></td></tr>";

    // Raw
    html += QString("<tr><td colspan='2'><small><b>原始 Payload:</b> <tt>%1</tt></small></td></tr>")
        .arg(QString(f.rawPayload.toHex(' ')).toUpper());

    html += "</table>";
    return html;
}
