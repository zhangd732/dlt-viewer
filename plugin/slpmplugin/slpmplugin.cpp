#include "slpmplugin.h"
#include "slpmwidget.h"
#include "qdltargument.h"

#include <QCoreApplication>
#include <QDir>
#include <QMutexLocker>

SlpmPlugin::SlpmPlugin()  = default;
SlpmPlugin::~SlpmPlugin() = default;

QString  SlpmPlugin::name()                   { return "SLPM Decoder Plugin"; }
QString  SlpmPlugin::pluginVersion()          { return SLPM_PLUGIN_VERSION; }
QString  SlpmPlugin::pluginInterfaceVersion() { return PLUGIN_INTERFACE_VERSION; }
QString  SlpmPlugin::description()            { return "VIUMR SLPM 休眠唤醒报文通用解析 (JSON 协议驱动)"; }
QString  SlpmPlugin::error()                  { return {}; }
bool     SlpmPlugin::saveConfig(QString)      { return true; }
QStringList SlpmPlugin::infoConfig()          { return {}; }

bool SlpmPlugin::loadConfig(QString filename)
{
    if (!filename.isEmpty()) {
        // User has explicitly configured a protocols directory via the plugin dialog.
        m_configDir = filename;
        m_engine.loadProtocols(filename);
    } else {
        // dlt-viewer calls loadConfig("") at plugin-enable time when no config is set.
        // Use the default discovery path; skip if protocols are already loaded.
        if (m_engine.allProtocols().isEmpty())
            loadProtocolsFromDefaultDir();
    }
    if (m_widget)
        m_widget->updateProtocolList(m_engine.allProtocols());
    return true;
}

void SlpmPlugin::loadProtocolsFromDefaultDir()
{
    if (!m_configDir.isEmpty()) return; // explicit config takes precedence
    if (!m_engine.allProtocols().isEmpty()) return; // already loaded, don't reload

    QString appDir = QCoreApplication::applicationDirPath();

    // Search order:
    //  1. <appDir>/plugins/protocols/  — matches cmake install layout and build output
    //  2. <appDir>/protocols/          — simple development fallback
    QStringList candidates = {
        appDir + "/plugins/protocols",
        appDir + "/protocols",
    };

    for (const QString &dir : candidates) {
        if (QDir(dir).exists()) {
            m_engine.loadProtocols(dir);
            return;
        }
    }

    qWarning() << "SlpmPlugin: protocols directory not found. Searched:" << candidates;
}

QWidget *SlpmPlugin::initViewer()
{
    loadProtocolsFromDefaultDir();
    m_widget = new SlpmWidget();
    m_widget->updateProtocolList(m_engine.allProtocols());
    return m_widget;
}

void SlpmPlugin::initFileStart(QDltFile *file)
{
    m_dltFile = file;
    QMutexLocker lock(&m_mutex);
    m_buffer.clear();
}

void SlpmPlugin::initMsg(int index, QDltMsg &msg)
{
    DecodedFrame frame;
    if (processMsg(index, msg, frame)) {
        QMutexLocker lock(&m_mutex);
        m_buffer.append(frame);
    }
}

void SlpmPlugin::initMsgDecoded(int, QDltMsg &) {}

void SlpmPlugin::initFileFinish()
{
    QList<DecodedFrame> frames;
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

void SlpmPlugin::updateMsg(int index, QDltMsg &msg)
{
    DecodedFrame frame;
    if (processMsg(index, msg, frame)) {
        QMutexLocker lock(&m_mutex);
        m_buffer.append(frame);
    }
}

void SlpmPlugin::updateMsgDecoded(int, QDltMsg &) {}

void SlpmPlugin::updateFileFinish()
{
    QList<DecodedFrame> frames;
    {
        QMutexLocker lock(&m_mutex);
        frames = std::move(m_buffer);
    }
    if (m_widget && !frames.isEmpty())
        m_widget->addFrames(frames);
}

void SlpmPlugin::selectedIdxMsg(int, QDltMsg &)        {}
void SlpmPlugin::selectedIdxMsgDecoded(int, QDltMsg &) {}

QByteArray SlpmPlugin::extractPayload(QDltMsg &msg, int expectedLen)
{
    if (msg.getMode() == QDltMsg::DltModeVerbose) {
        msg.parseArguments();
        for (int i = 0; i < msg.sizeArguments(); i++) {
            QDltArgument arg;
            if (msg.getArgument(i, arg) &&
                arg.getTypeInfo() == QDltArgument::DltTypeInfoRawd) {
                QByteArray d = arg.getData();
                if (d.size() == expectedLen) return d;
            }
        }
    }
    QByteArray p = msg.getPayload();
    if (p.size() == expectedLen)     return p;
    if (p.size() == expectedLen + 4) return p.mid(4);
    if (p.size() == expectedLen + 6) return p.mid(6);
    return p;
}

bool SlpmPlugin::processMsg(int index, QDltMsg &msg, DecodedFrame &out)
{
    QString appId = msg.getApid().trimmed();
    QString ctxId = msg.getCtid().trimmed();

    if (!m_engine.hasAppId(appId)) return false;

    int expectedLen = 0;
    const ProtocolDef *proto = m_engine.match(appId, ctxId);
    if (proto) expectedLen = proto->payloadLength;

    QByteArray raw = extractPayload(msg, expectedLen);

    out = m_engine.decode(index, msg.getTimeString(), msg.getEcuid().trimmed(),
                          appId, ctxId, raw);
    return true;
}
