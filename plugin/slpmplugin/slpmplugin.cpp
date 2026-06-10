#include "slpmplugin.h"
#include "slpmwidget.h"
#include "qdltargument.h"
#include <QMutexLocker>

SlpmPlugin::SlpmPlugin()  = default;
SlpmPlugin::~SlpmPlugin() = default;

QString SlpmPlugin::name()                   { return "SLPM Decoder Plugin"; }
QString SlpmPlugin::pluginVersion()          { return SLPM_PLUGIN_VERSION; }
QString SlpmPlugin::pluginInterfaceVersion() { return PLUGIN_INTERFACE_VERSION; }
QString SlpmPlugin::description()            { return "VIUMR SLPM 休眠唤醒报文解析 (AppId=SLPM, CtxId=MR01)"; }
QString SlpmPlugin::error()                  { return {}; }
bool    SlpmPlugin::loadConfig(QString)      { return true; }
bool    SlpmPlugin::saveConfig(QString)      { return true; }
QStringList SlpmPlugin::infoConfig()         { return {}; }

QWidget *SlpmPlugin::initViewer() {
    m_widget = new SlpmWidget();
    return m_widget;
}

void SlpmPlugin::initFileStart(QDltFile *file) {
    m_dltFile = file;
    QMutexLocker lock(&m_mutex);
    m_buffer.clear();
}

void SlpmPlugin::initMsg(int index, QDltMsg &msg) {
    SlpmFrame frame;
    if (processMsg(index, msg, frame)) {
        QMutexLocker lock(&m_mutex);
        m_buffer.append(frame);
    }
}

void SlpmPlugin::initMsgDecoded(int, QDltMsg &) {}

void SlpmPlugin::initFileFinish() {
    QList<SlpmFrame> frames;
    {
        QMutexLocker lock(&m_mutex);
        frames = std::move(m_buffer);
    }
    if (m_widget) {
        m_widget->clearAll();
        m_widget->addFrames(frames);
    }
}

void SlpmPlugin::updateFileStart() {}

void SlpmPlugin::updateMsg(int index, QDltMsg &msg) {
    SlpmFrame frame;
    if (processMsg(index, msg, frame)) {
        QMutexLocker lock(&m_mutex);
        m_buffer.append(frame);
    }
}

void SlpmPlugin::updateMsgDecoded(int, QDltMsg &) {}

void SlpmPlugin::updateFileFinish() {
    QList<SlpmFrame> frames;
    {
        QMutexLocker lock(&m_mutex);
        frames = std::move(m_buffer);
    }
    if (m_widget && !frames.isEmpty())
        m_widget->addFrames(frames);
}

void SlpmPlugin::selectedIdxMsg(int, QDltMsg &)        {}
void SlpmPlugin::selectedIdxMsgDecoded(int, QDltMsg &) {}

bool SlpmPlugin::processMsg(int index, QDltMsg &msg, SlpmFrame &out) {
    if (msg.getApid().trimmed() != "SLPM" || msg.getCtid().trimmed() != "MR01")
        return false;

    out.msgIndex  = index;
    out.timestamp = msg.getTimeString();
    out.ecuId     = msg.getEcuid().trimmed();

    QByteArray raw;

    // Path 1: verbose message — look for a RAW argument of exactly 15 bytes
    if (msg.getMode() == QDltMsg::DltModeVerbose) {
        msg.parseArguments();
        for (int i = 0; i < msg.sizeArguments(); i++) {
            QDltArgument arg;
            if (msg.getArgument(i, arg) &&
                arg.getTypeInfo() == QDltArgument::DltTypeInfoRawd) {
                QByteArray d = arg.getData();
                if (d.size() == 15) { raw = d; break; }
            }
        }
    }

    // Path 2: raw payload at various offsets
    if (raw.size() != 15) {
        QByteArray p = msg.getPayload();
        if (p.size() == 15)       raw = p;
        else if (p.size() == 19)  raw = p.mid(4);   // non-verbose: 4-byte msgId prefix
        else if (p.size() == 21)  raw = p.mid(6);   // verbose RAW: 4 type_info + 2 len
        else                      raw = p;           // unknown layout, store as-is
    }

    out.validLength = (raw.size() == 15);
    out.rawPayload  = out.validLength ? raw : msg.getPayload();

    if (out.validLength)
        SlpmDecoder::decode(raw, out);

    return true;
}
