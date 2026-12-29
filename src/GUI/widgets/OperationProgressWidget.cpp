#include "OperationProgressWidget.h"
#include <QProgressBar>
#include <QLabel>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QTimer>
#include <QString>
#include <QHash>
#include <QLocale>

namespace recoverysuite {
namespace gui {
namespace widgets {

namespace {
QString friendlyOperation(const QString& name) {
    static const QHash<QString, QString> names{
        {"disk_scan", QObject::tr("Searching the drive for lost files")},
        {"disk_recovery", QObject::tr("Recovering selected files")},
        {"disk_rescue", QObject::tr("Rescuing readable sectors to an image")},
        {"disk_preview", QObject::tr("Reading a preview")},
        {"disk_save_scan", QObject::tr("Saving scan results")},
        {"disk_load_scan", QObject::tr("Opening saved scan")},
        {"carving", QObject::tr("Signature search")}};
    return names.value(name, name);
}
}

OperationProgressWidget::OperationProgressWidget(QWidget *parent)
    : QWidget(parent) {
    setupUI();
}

OperationProgressWidget::~OperationProgressWidget() {
    // Destructor
}

void OperationProgressWidget::setupUI() {
    // Main layout
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 4, 0, 0);
    mainLayout->setSpacing(10);

    // Progress group box
    progressGroupBox_ = new QGroupBox(tr("Progress"), this);
    progressLayout_ = new QVBoxLayout(progressGroupBox_);
    progressLayout_->setContentsMargins(15, 20, 15, 15);
    progressLayout_->setSpacing(10);

    // Operation name label
    operationLabel_ = new QLabel(tr("No operation running"), this);
    operationLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    operationLabel_->setProperty("role", "subheading");
    progressLayout_->addWidget(operationLabel_);

    // Progress bar
    progressBar_ = new QProgressBar(this);
    progressBar_->setMinimum(0);
    progressBar_->setMaximum(100);
    progressBar_->setValue(0);
    progressBar_->setTextVisible(true);
    progressBar_->setMinimumHeight(26);
    progressLayout_->addWidget(progressBar_);

    // Status label
    statusLabel_ = new QLabel(tr("Ready"), this);
    statusLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    statusLabel_->setProperty("role", "notice");
    progressLayout_->addWidget(statusLabel_);

    // Details label
    detailsLabel_ = new QLabel("", this);
    detailsLabel_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    detailsLabel_->setWordWrap(true);
    detailsLabel_->setProperty("role", "hint");
    progressLayout_->addWidget(detailsLabel_);

    // Additional labels for detailed information
    processedBytesLabel_ = new QLabel(tr("Processed: 0 bytes"), this);
    processedBytesLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    processedBytesLabel_->setProperty("role", "hint");
    progressLayout_->addWidget(processedBytesLabel_);

    totalBytesLabel_ = new QLabel(tr("Total: unknown"), this);
    totalBytesLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    totalBytesLabel_->setProperty("role", "hint");
    progressLayout_->addWidget(totalBytesLabel_);

    elapsedTimeLabel_ = new QLabel(tr("Elapsed: 0s"), this);
    elapsedTimeLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    elapsedTimeLabel_->setProperty("role", "hint");
    progressLayout_->addWidget(elapsedTimeLabel_);

    recoveredItemsLabel_ = new QLabel(tr("Found or recovered: %1 items").arg(0), this);
    recoveredItemsLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    recoveredItemsLabel_->setProperty("role", "hint");
    progressLayout_->addWidget(recoveredItemsLabel_);

    failedItemsLabel_ = new QLabel(tr("Failed: 0 items"), this);
    failedItemsLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    failedItemsLabel_->setProperty("role", "hint");
    progressLayout_->addWidget(failedItemsLabel_);

    cancellableLabel_ = new QLabel(tr("Can be cancelled: no"), this);
    cancellableLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    cancellableLabel_->setProperty("role", "hint");
    progressLayout_->addWidget(cancellableLabel_);

    // Add group box to main layout
    mainLayout->addWidget(progressGroupBox_);

    // Add stretch to push everything to top
    mainLayout->addStretch();

    setLayout(mainLayout);
}

void OperationProgressWidget::updateProgress(const QString& operationName, int progress, const QString& statusText) {
    // Update operation name
    operationLabel_->setText(friendlyOperation(operationName));

    // Update progress bar
    progressBar_->setRange(0, 100);
    progressBar_->setValue(progress);

    // Update status label
    statusLabel_->setText(statusText);

    // Reset detailed labels to default values
    processedBytesLabel_->setText(tr("Processed: 0 bytes"));
    totalBytesLabel_->setText(tr("Total: unknown"));
    elapsedTimeLabel_->setText(tr("Elapsed: 0s"));
    recoveredItemsLabel_->setText(tr("Found or recovered: %1 items").arg(0));
    failedItemsLabel_->setText(tr("Failed: 0 items"));
    cancellableLabel_->setText(tr("Can be cancelled: no"));
}

void OperationProgressWidget::updateProgress(const QString& operationName,
                                            int progress,
                                            const QString& statusText,
                                            uint64_t processedBytes,
                                            uint64_t totalBytes,
                                            uint64_t elapsedSeconds,
                                            uint64_t recoveredItemsCount,
                                            uint64_t failedItemsCount,
                                            bool isCancellable) {
    // Update operation name
    operationLabel_->setText(friendlyOperation(operationName));

    // Update progress bar
    progressBar_->setRange(0, totalBytes > 0 ? 100 : 0);
    progressBar_->setValue(progress);

    // Update status label
    statusLabel_->setText(statusText);

    // Update detailed labels
    processedBytesLabel_->setText(totalBytes > 0 || processedBytes > 0 ? tr("Processed: %1").arg(QLocale().formattedDataSize(qint64(processedBytes), 1, QLocale::DataSizeSIFormat)) : tr("Processed: not reported"));
    if (totalBytes > 0) {
        totalBytesLabel_->setText(tr("Total: %1").arg(QLocale().formattedDataSize(qint64(totalBytes), 1, QLocale::DataSizeSIFormat)));
    } else {
        totalBytesLabel_->setText(tr("Total: unknown"));
    }
    elapsedTimeLabel_->setText(tr("Elapsed: %1 s").arg(elapsedSeconds));
    recoveredItemsLabel_->setText(tr("Found or recovered: %1 items").arg(recoveredItemsCount));
    failedItemsLabel_->setText(tr("Failed: %1 items").arg(failedItemsCount));
    cancellableLabel_->setText(isCancellable ? tr("Can be cancelled: yes") : tr("Can be cancelled: no"));
}

void OperationProgressWidget::resetProgress() {
    operationLabel_->setText(tr("No operation running"));
    progressBar_->setRange(0, 100);
    progressBar_->setValue(0);
    statusLabel_->setText(tr("Ready"));
    detailsLabel_->clear();
    // Reset detailed labels
    processedBytesLabel_->setText(tr("Processed: 0 bytes"));
    totalBytesLabel_->setText(tr("Total: unknown"));
    elapsedTimeLabel_->setText(tr("Elapsed: 0s"));
    recoveredItemsLabel_->setText(tr("Found or recovered: %1 items").arg(0));
    failedItemsLabel_->setText(tr("Failed: 0 items"));
    cancellableLabel_->setText(tr("Can be cancelled: no"));
}

} // namespace widgets
} // namespace gui
} // namespace recoverysuite