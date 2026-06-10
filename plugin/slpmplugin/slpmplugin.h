#pragma once
#include <QObject>
#include <QMutex>
#include <QList>
#include "plugininterface.h"
#include "slpmdecoder.h"

class SlpmWidget;

#define SLPM_PLUGIN_VERSION "1.0.0"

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
    bool processMsg(int index, QDltMsg &msg, SlpmFrame &out);

    SlpmWidget        *m_widget  = nullptr;
    QDltFile          *m_dltFile = nullptr;
    QMutex             m_mutex;
    QList<SlpmFrame>   m_buffer;
};
