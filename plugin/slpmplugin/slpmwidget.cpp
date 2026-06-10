#include "slpmwidget.h"
#include "slpmdecoder.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QHeaderView>
#include <QSplitter>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QFont>
#include <QColor>
#include <QDockWidget>

SlpmWidget::SlpmWidget(QWidget *parent) : QWidget(parent) {
    setWindowTitle("SLPM Decoder");
    setupUi();
}

void SlpmWidget::setupUi() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(4, 4, 4, 4);
    mainLayout->setSpacing(4);

    // Toolbar
    auto *toolBar = new QHBoxLayout();
    toolBar->addWidget(new QLabel("ECU:"));
    m_ecuCombo = new QComboBox();
    m_ecuCombo->addItem("All");
    m_ecuCombo->setMinimumWidth(90);
    toolBar->addWidget(m_ecuCombo);
    toolBar->addSpacing(12);
    m_countLabel = new QLabel("共 0 帧");
    toolBar->addWidget(m_countLabel);
    toolBar->addStretch();
    auto *clearBtn = new QPushButton("清空");
    clearBtn->setFixedWidth(54);
    toolBar->addWidget(clearBtn);
    auto *exportBtn = new QPushButton("导出 CSV");
    exportBtn->setFixedWidth(72);
    toolBar->addWidget(exportBtn);
    m_maxBtn = new QPushButton("最大化");
    m_maxBtn->setFixedWidth(62);
    m_maxBtn->setToolTip("在独立窗口中最大化显示");
    toolBar->addWidget(m_maxBtn);
    mainLayout->addLayout(toolBar);

    // Splitter: table on top, detail below
    auto *splitter = new QSplitter(Qt::Vertical);

    m_table = new QTableWidget();
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({"时间戳", "ECU", "原始 Payload", "解码摘要"});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Interactive);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setColumnWidth(0, 130);
    m_table->setColumnWidth(1, 60);
    m_table->setColumnWidth(2, 235);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(false);
    m_table->verticalHeader()->setDefaultSectionSize(22);
    m_table->verticalHeader()->setVisible(false);
    m_table->setFont(QFont("Courier New", 9));
    splitter->addWidget(m_table);

    m_detail = new QTextEdit();
    m_detail->setReadOnly(true);
    m_detail->setMinimumHeight(180);
    m_detail->setPlaceholderText("点击上方列表中的行查看详情...");
    splitter->addWidget(m_detail);

    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    mainLayout->addWidget(splitter);

    connect(m_table, &QTableWidget::cellClicked, this, &SlpmWidget::onCellClicked);
    connect(m_ecuCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SlpmWidget::onEcuFilterChanged);
    connect(clearBtn,  &QPushButton::clicked, this, &SlpmWidget::onClearClicked);
    connect(exportBtn, &QPushButton::clicked, this, &SlpmWidget::onExportCsvClicked);
    connect(m_maxBtn,  &QPushButton::clicked, this, &SlpmWidget::onMaximizeClicked);
}

QColor SlpmWidget::rowColor(const SlpmFrame &f) const {
    if (!f.validLength) return QColor(0xe9, 0xec, 0xef);  // gray
    switch (f.ecuMainState) {
        case 3: return QColor(0xd4, 0xed, 0xda);  // green  - Wake
        case 1: return QColor(0xcc, 0xe5, 0xff);  // blue   - Sleep
        case 2: return QColor(0xff, 0xf3, 0xcd);  // yellow - ReadySleep
        default: return Qt::white;
    }
}

void SlpmWidget::rebuildTable() {
    m_filtered.clear();
    for (int i = 0; i < m_allFrames.size(); i++) {
        if (m_ecuFilter.isEmpty() || m_allFrames[i].ecuId == m_ecuFilter)
            m_filtered.append(i);
    }

    m_table->setUpdatesEnabled(false);
    m_table->blockSignals(true);
    m_table->setRowCount(m_filtered.size());

    for (int row = 0; row < m_filtered.size(); row++) {
        const SlpmFrame &f = m_allFrames[m_filtered[row]];
        QColor bg = rowColor(f);

        QString hexStr = QString(f.rawPayload.left(15).toHex(' ')).toUpper();
        auto *i0 = new QTableWidgetItem(f.timestamp);
        auto *i1 = new QTableWidgetItem(f.ecuId);
        auto *i2 = new QTableWidgetItem(hexStr);
        auto *i3 = new QTableWidgetItem(SlpmDecoder::buildSummary(f));

        QColor fg = f.validLength ? Qt::black : QColor(0x77, 0x77, 0x77);
        for (auto *item : {i0, i1, i2, i3}) {
            item->setBackground(bg);
            item->setForeground(fg);
        }
        if (f.validLength && f.localKeepType != 0)
            i3->setForeground(QColor(0xdc, 0x35, 0x45));

        m_table->setItem(row, 0, i0);
        m_table->setItem(row, 1, i1);
        m_table->setItem(row, 2, i2);
        m_table->setItem(row, 3, i3);
    }

    m_table->blockSignals(false);
    m_table->setUpdatesEnabled(true);
    updateCountLabel();
}

void SlpmWidget::addFrames(const QList<SlpmFrame> &frames) {
    // Collect new ECU IDs
    QStringList existing;
    for (int i = 1; i < m_ecuCombo->count(); i++)
        existing.append(m_ecuCombo->itemText(i));

    for (const SlpmFrame &f : frames) {
        m_allFrames.append(f);
        if (!f.ecuId.isEmpty() && !existing.contains(f.ecuId)) {
            existing.append(f.ecuId);
            m_ecuCombo->addItem(f.ecuId);
        }
    }
    rebuildTable();
}

void SlpmWidget::clearAll() {
    m_allFrames.clear();
    m_filtered.clear();
    m_table->setRowCount(0);
    m_detail->clear();
    m_ecuCombo->blockSignals(true);
    m_ecuCombo->clear();
    m_ecuCombo->addItem("All");
    m_ecuCombo->blockSignals(false);
    m_ecuFilter.clear();
    updateCountLabel();
}

void SlpmWidget::updateCountLabel() {
    int total    = m_allFrames.size();
    int filtered = m_filtered.size();
    if (m_ecuFilter.isEmpty() || filtered == total)
        m_countLabel->setText(QString("共 %1 帧").arg(total));
    else
        m_countLabel->setText(QString("%1 / %2 帧").arg(filtered).arg(total));
}

void SlpmWidget::showDetail(int filteredRow) {
    if (filteredRow < 0 || filteredRow >= m_filtered.size()) return;
    const SlpmFrame &f = m_allFrames[m_filtered[filteredRow]];
    m_detail->setHtml(SlpmDecoder::buildDetail(f));
}

void SlpmWidget::onCellClicked(int row, int /*col*/) {
    showDetail(row);
}

void SlpmWidget::onEcuFilterChanged(int idx) {
    m_ecuFilter = (idx <= 0) ? QString() : m_ecuCombo->itemText(idx);
    rebuildTable();
}

void SlpmWidget::onClearClicked() {
    clearAll();
}

void SlpmWidget::onMaximizeClicked() {
    // 向上遍历 parent 层级，找到 dlt-viewer 嵌套的 QDockWidget
    QDockWidget *dock = nullptr;
    QWidget *p = parentWidget();
    while (p) {
        dock = qobject_cast<QDockWidget *>(p);
        if (dock) break;
        p = p->parentWidget();
    }

    if (dock) {
        if (!dock->isFloating()) {
            dock->setFloating(true);
            dock->showMaximized();
            m_maxBtn->setText("还原");
        } else if (dock->isMaximized()) {
            dock->showNormal();
            m_maxBtn->setText("最大化");
        } else {
            dock->showMaximized();
            m_maxBtn->setText("还原");
        }
    } else {
        // 未找到 QDockWidget（理论上不会发生）：直接对自身操作
        if (isMaximized()) { showNormal(); m_maxBtn->setText("最大化"); }
        else                { showMaximized(); m_maxBtn->setText("还原"); }
    }
}

void SlpmWidget::onExportCsvClicked() {
    if (m_filtered.isEmpty()) return;

    QString path = QFileDialog::getSaveFileName(
        this, "导出 CSV", "slpm_export.csv", "CSV Files (*.csv)");
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;

    // UTF-8 BOM for Excel compatibility
    file.write("\xEF\xBB\xBF");
    QTextStream ts(&file);

    ts << "时间戳,ECU,"
       << "CAN_NM_当前,CAN_NM_上次,"
       << "本地唤醒源,NM唤醒类型,本地保持源,IO唤醒源,ECU主状态,"
       << "CAN_VIUBUS,ETH_SYN,ETH_DCM,LIN1,LIN2,LIN3,ETH_DLT,ETH_VLAN2,"
       << "原始HEX,有效\n";

    for (int i : m_filtered) {
        const SlpmFrame &f = m_allFrames[i];
        ts << f.timestamp << "," << f.ecuId << ",";
        if (f.validLength) {
            ts << SlpmDecoder::canNmStateName(f.canNmState)    << ","
               << SlpmDecoder::canNmStateName(f.lastCanNmState) << ","
               << SlpmDecoder::localWakeSrcName(f.localWakeSrc) << ","
               << SlpmDecoder::nmWakeTypeName(f.nmWakeType)     << ","
               << SlpmDecoder::localKeepTypeName(f.localKeepType) << ","
               << SlpmDecoder::wakeUpSourceName(f.wakeUpSource) << ","
               << SlpmDecoder::ecuMainStateName(f.ecuMainState);
            for (int j = 0; j < 8; j++)
                ts << "," << SlpmDecoder::comStateName(f.comState[j]);
        } else {
            ts << ",,,,,,,,,,,,,,,,";
        }
        ts << "," << QString(f.rawPayload.toHex(' ')).toUpper()
           << "," << (f.validLength ? "Y" : "N") << "\n";
    }
}
