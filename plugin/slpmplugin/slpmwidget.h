#pragma once
#include "protocolengine.h"
#include <QWidget>
#include <QList>

class QTableWidget;
class QTextEdit;
class QComboBox;
class QLabel;
class QPushButton;

class SlpmWidget : public QWidget {
    Q_OBJECT
public:
    explicit SlpmWidget(QWidget *parent = nullptr);

    // Called after engine loads protocols so the dropdown can be populated.
    void updateProtocolList(const QList<ProtocolDef> &protocols);
    void addFrames(const QList<DecodedFrame> &frames);
    void clearAll();

private slots:
    void onCellClicked(int row, int col);
    void onProtocolFilterChanged(int idx);
    void onEcuFilterChanged(int idx);
    void onClearClicked();
    void onMaximizeClicked();

private:
    void setupUi();
    void rebuildTable();
    void showDetail(int filteredRow);
    void updateCountLabel();

    QString   buildDetailHtml(const DecodedFrame &f) const;
    QColor    rowBgColor(const DecodedFrame &f) const;
    QString   rawHex(const QByteArray &data, int maxBytes = 15) const;

    QTableWidget *m_table        = nullptr;
    QTextEdit    *m_detail       = nullptr;
    QComboBox    *m_protoCombo   = nullptr; // protocol filter
    QComboBox    *m_ecuCombo     = nullptr; // ECU filter
    QLabel       *m_countLabel   = nullptr;
    QPushButton  *m_maxBtn       = nullptr;

    QList<DecodedFrame> m_allFrames;
    QList<int>          m_filtered;    // indices into m_allFrames passing both filters
    QString             m_protoFilter; // empty = Auto (all)
    QString             m_ecuFilter;   // empty = All
};
