#pragma once
#include <QObject>
#include <QMutex>
#include <QList>
#include "plugininterface.h"
#include "protocolengine.h"

class SlpmWidget;

#define SLPM_PLUGIN_VERSION "2.0.0"

class SlpmPlugin : public QObject,
                   public QDLTPluginInterface,
                   public QDltPluginViewerInterface
{
    Q_OBJECT
    Q_INTERFACES(QDLTPluginInterface)
    Q_INTERFACES(QDltPluginViewerInterface)
    Q_PLUGIN_METADATA(IID "org.covesa.DLT.SlpmPlugin")

public:
    SlpmPlugin();
    ~SlpmPlugin() override;

    // QDLTPluginInterface
    QString name() override;
    QString pluginVersion() override;
    QString pluginInterfaceVersion() override;
    QString description() override;
    QString error() override;
    bool loadConfig(QString filename) override;
    bool saveConfig(QString filename) override;
    QStringList infoConfig() override;

    // QDltPluginViewerInterface
    QWidget *initViewer() override;
    void initFileStart(QDltFile *file) override;
    void initFileFinish() override;
    void initMsg(int index, QDltMsg &msg) override;
    void initMsgDecoded(int index, QDltMsg &msg) override;
    void updateFileStart() override;
    void updateFileFinish() override;
    void updateMsg(int index, QDltMsg &msg) override;
    void updateMsgDecoded(int index, QDltMsg &msg) override;
    void selectedIdxMsg(int index, QDltMsg &msg) override;
    void selectedIdxMsgDecoded(int index, QDltMsg &msg) override;

private:
    void         loadProtocolsFromDefaultDir();
    static QByteArray extractPayload(QDltMsg &msg, int expectedLen);
    bool         processMsg(int index, QDltMsg &msg, DecodedFrame &out);

    SlpmWidget      *m_widget    = nullptr;
    QDltFile        *m_dltFile   = nullptr;
    ProtocolEngine   m_engine;
    QString          m_configDir; // set by loadConfig(); empty → use default dir
    QMutex           m_mutex;
    QList<DecodedFrame> m_buffer;
};
