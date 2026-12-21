#include "SourceDiscoveryWidget.h"
#include "GUI/core/DeviceAccess.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QFileDialog>
#include <QGroupBox>
#include <QTreeWidget>
#include <QHeaderView>
#include <QStyle>
namespace recoverysuite::gui::widgets {
SourceDiscoveryWidget::SourceDiscoveryWidget(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this); layout->setContentsMargins(0, 4, 0, 0); layout->setSpacing(10);
    auto* heading = new QLabel(tr("Recover lost data from a drive"), this);
    heading->setProperty("role", "heading"); layout->addWidget(heading);
    auto* help = new QLabel(tr("Deleted files, a lost partition, or a drive disconnected during a write? Select the affected drive, scan for recoverable files, then save your selection to another drive."), this);
    help->setWordWrap(true); help->setProperty("role", "hint"); layout->addWidget(help);
    drives_ = new QTreeWidget(this); drives_->setObjectName("connectedDrives");
    drives_->setHeaderLabels({tr("Drive"),tr("Capacity"),tr("Device path")});
    drives_->setAlternatingRowColors(true); drives_->setIconSize(QSize(22, 22)); drives_->setUniformRowHeights(true);
    drives_->setRootIsDecorated(false); drives_->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    drives_->header()->setStretchLastSection(true); layout->addWidget(drives_);
    auto* actions = new QHBoxLayout;
    auto* refresh = new QPushButton(tr("Refresh drives"), this); refresh->setObjectName("refreshDrives");
    refresh->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));
    auto* select = new QPushButton(tr("Use selected drive"), this); select->setObjectName("openPhysicalDrive");
    select->setProperty("role", "primary"); select->setEnabled(false);
    connect(drives_, &QTreeWidget::currentItemChanged, select, [select](QTreeWidgetItem* item) { select->setEnabled(item); });
    connect(drives_, &QTreeWidget::itemDoubleClicked, select, &QPushButton::click);
    actions->addWidget(refresh); actions->addStretch(); actions->addWidget(select); layout->addLayout(actions);
    connect(refresh, &QPushButton::clicked, this, &SourceDiscoveryWidget::onRefreshClicked);
    connect(select, &QPushButton::clicked, this, [this] {
        const auto* row = drives_->currentItem();
        if (!row || !service_) { status_->setText(tr("Select a connected drive first.")); return; }
        try {
            const auto source = service_->openDevice(row->data(0, Qt::UserRole).toString().toStdString());
            status_->setText(tr("Drive opened read-only.")); emit sourceSelected(QString::fromStdString(source.devicePath));
        } catch (const std::exception& error) { status_->setText(QString::fromUtf8(error.what())); }
    });
    auto* authorize=new QPushButton(this);authorize->setObjectName("authorizeSourceAccess");
#ifdef _WIN32
    authorize->setText(tr("Open administrator window…"));
#else
    authorize->setText(tr("Authorize read-only access…"));
#endif
    layout->addWidget(authorize);
    connect(authorize,&QPushButton::clicked,this,[this] {
        const auto* row=drives_->currentItem();
        if(!row || !service_) {status_->setText(tr("Select a connected drive first."));return;}
        const auto path=row->data(0,Qt::UserRole).toString();
        window()->setEnabled(false);
        try {
#ifdef __linux__
            const auto descriptor=core::authorizeReadOnlyDevice(path);
            const auto source=service_->openDevice(path.toStdString(),descriptor.fileDescriptor());
            window()->setEnabled(true);status_->setText(tr("Authorized read-only access. Source state was not changed."));
            emit sourceSelected(QString::fromStdString(source.devicePath));
#elif defined(_WIN32)
            core::requestAdministratorWindow();window()->setEnabled(true);
            status_->setText(tr("Use the new administrator window and select this drive again. The source must still be offline."));
#else
            throw std::runtime_error("Device authorization is available on Windows and Linux");
#endif
        } catch(const std::exception& error) {window()->setEnabled(true);status_->setText(QString::fromUtf8(error.what()));}
    });
    auto* access = new QLabel(tr("Source access is read-only. Unmount its volumes on Linux or take the source disk offline on Windows first; system drives cannot be scanned while in use. Device permissions may be required. RecoverySuite never changes this state automatically."), this);
    access->setWordWrap(true); access->setProperty("role", "notice"); layout->addWidget(access);
    auto* imageToggle = new QPushButton(tr("Open an existing disk image instead…"), this); imageToggle->setObjectName("imageSourceOptions"); imageToggle->setProperty("role", "link"); imageToggle->setCursor(Qt::PointingHandCursor); layout->addWidget(imageToggle);
    auto* image = new QGroupBox(tr("Optional image source"), this); auto* imageLayout = new QVBoxLayout(image);
    auto* form = new QFormLayout;
    path_ = new QLineEdit(this); path_->setObjectName("imagePath"); form->addRow(tr("Image file"), path_);
    sectorSize_ = new QComboBox(this); sectorSize_->setObjectName("imageSectorSize");
    for (int size : {512,1024,2048,4096}) sectorSize_->addItem(QString::number(size), size);
    form->addRow(tr("Sector size"), sectorSize_); imageLayout->addLayout(form);
    auto* imageActions = new QHBoxLayout;
    auto* browse = new QPushButton(tr("Browse…"), this); auto* open = new QPushButton(tr("Open image"), this); open->setObjectName("openImage"); open->setProperty("role", "primary");
    imageActions->addWidget(browse); imageActions->addWidget(open); imageLayout->addLayout(imageActions);
    layout->addWidget(image); image->hide();
    connect(imageToggle, &QPushButton::clicked, image, [image] { image->setVisible(!image->isVisible()); });
    connect(browse, &QPushButton::clicked, this, [this] {
        const auto file = QFileDialog::getOpenFileName(this, tr("Choose disk image"), {}, tr("Disk images (*.img *.raw *.dd);;All files (*)"));
        if (!file.isEmpty()) path_->setText(file);
    });
    connect(open, &QPushButton::clicked, this, [this] { openImagePath(path_->text(), sectorSize_->currentData().toUInt()); });
    status_ = new QLabel(tr("Select the drive that contained your missing files"), this); status_->setObjectName("sourceStatus");
    status_->setWordWrap(true); status_->setTextFormat(Qt::PlainText); status_->setProperty("role", "status"); layout->addWidget(status_);
}
void SourceDiscoveryWidget::setRecoveryService(application::service::GUIRecoveryService* service) { service_ = service; onRefreshClicked(); }
void SourceDiscoveryWidget::onRefreshClicked() {
    drives_->clear(); if (!service_) return;
    try {
        for (const auto& drive : service_->enumerateStorageDevices()) {
            if(!drive.totalBytes)continue;
            auto* row = new QTreeWidgetItem(drives_);
            row->setIcon(0, style()->standardIcon(QStyle::SP_DriveHDIcon));
            row->setText(0, QString::fromStdString(drive.modelNumber.empty() ? "Unnamed drive" : drive.modelNumber));
            row->setText(1, drive.totalBytes>=1000000000 ? tr("%1 GB").arg(double(drive.totalBytes)/1000000000.0,0,'f',1) : tr("%1 MB").arg(double(drive.totalBytes)/1000000.0,0,'f',1));
            row->setText(2, QString::fromStdString(drive.devicePath)); row->setData(0,Qt::UserRole,row->text(2));
        }
        status_->setText(drives_->topLevelItemCount() ? tr("Select a source drive. Recovered files must go to a different drive.") : tr("No drives reported. Refresh after reconnecting the drive, or open an existing image."));
    } catch (const std::exception& error) { status_->setText(QString::fromUtf8(error.what())); }
}
void SourceDiscoveryWidget::openImagePath(const QString& path, uint32_t sectorSize) {
    if (!service_) { status_->setText(tr("Recovery service is unavailable")); return; }
    try {
        const auto source = service_->openImage(path.toStdString(), sectorSize); path_->setText(QString::fromStdString(source.devicePath));
        status_->setText(tr("Opened read-only: %1 bytes").arg(source.totalBytes)); emit sourceSelected(QString::fromStdString(source.devicePath));
    } catch (const std::exception& failure) { status_->setText(QString::fromUtf8(failure.what())); }
}
}
