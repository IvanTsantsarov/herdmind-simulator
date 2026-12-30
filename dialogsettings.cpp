#include <QMessageBox>
#include <QFileDialog>
#include <QToolTip>
#include "mainwindow.h"
#include "dialogsettings.h"
#include "chirpstack.h"
#include "ui_dialogsettings.h"

#define ERROR_COLOR QColor(255, 200, 200)
#define OK_COLOR QColor(200, 255, 200)

const QRegularExpression DialogSettings::mRegexProfileId =
    QRegularExpression(R"(^[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12}$)");

const QRegularExpression DialogSettings::mRegexId =
    QRegularExpression(R"(^[0-9a-fA-F]{16})");

const QRegularExpression DialogSettings::mRegexKey =
    QRegularExpression(R"(^eyJ[A-Za-z0-9_-]+\.eyJ[A-Za-z0-9_-]+\.[A-Za-z0-9_-]+\z)");


DialogSettings::DialogSettings(QSettings& s, bool isExternal, QWidget *parent)
    : QDialog(parent),
    mSettings(s),
    ui(new Ui::DialogSettings)
{
    ui->setupUi(this);
    mIsExternal = isExternal;
    ui->labelURL->setVisible(isExternal);
    ui->editRestURL->setVisible(isExternal);

    ui->labelAddr->setVisible(isExternal);
    ui->editMqttAddress->setVisible(isExternal);

    connect(ui->btnImport, &QPushButton::clicked, this, &DialogSettings::onBtnImportClicked);
    loadSettings();
}



void DialogSettings::loadSettings()
{
    ui->editAppId->setText(mSettings.value("Chirpstack/appId").toString());
    ui->editTenantId->setText(mSettings.value("Chirpstack/tenantId").toString());
    // ui->editBolusProfileId->setText(mSettings.value("Chirpstack/bolusProfileId").toString());
    ui->editCollarProfileId->setText(mSettings.value("Chirpstack/collarProfileId").toString());
    ui->editGatewayId->setText(mSettings.value("Chirpstack/gatewayId").toString());
    ui->editApiKey->setText(mSettings.value("Chirpstack/apiKey").toString());
    ui->editTenantKey->setText(mSettings.value("Chirpstack/tenantKey").toString());

    if( mIsExternal ) {
        ui->editRestURL->setText(mSettings.value("Chirpstack/apiUrl").toString());
        ui->spinRestPort->setValue(mSettings.value("Chirpstack/apiPort").toInt());
        ui->editMqttAddress->setText(mSettings.value("MQTT/address").toString());
        ui->spinMqttPort->setValue(mSettings.value("MQTT/port").toInt());
    }

}

void DialogSettings::saveSettings()
{
    mSettings.setValue("Chirpstack/appId", ui->editAppId->text());
    mSettings.setValue("Chirpstack/tenantId", ui->editTenantId->text());
    // ui->editBolusProfileId->setText(mSettings.value("Chirpstack/bolusProfileId").toString());
    mSettings.setValue("Chirpstack/collarProfileId", ui->editCollarProfileId->text());
    mSettings.setValue("Chirpstack/gatewayId", ui->editGatewayId->text());
    mSettings.setValue("Chirpstack/apiKey", ui->editApiKey->text());
    mSettings.setValue("Chirpstack/tenantKey", ui->editTenantKey->text());

    if( mIsExternal ) {
        mSettings.setValue("Chirpstack/apiUrl", ui->editRestURL->text());
        mSettings.setValue("Chirpstack/apiPort", ui->spinRestPort->value());
        mSettings.setValue("MQTT/address", ui->editMqttAddress->text());
        mSettings.setValue("MQTT/port", ui->spinMqttPort->value());
    }

    mSettings.sync();

    if( mSettings.status() != QSettings::NoError ) {
        qCritical() << "DialogSettings: Error saving Settings" << mSettings.fileName()
            << (mSettings.isWritable() ? "" : "File is READONLY.");
    }

    QToolTip::showText( QCursor::pos(), "Settings saved!");
}

QColor DialogSettings::setColor(QWidget* w, const QColor &newColor)
{
    QPalette p = w->palette();
    QColor oldColor = p.color(QPalette::Base);
    p.setColor(QPalette::Base, newColor);
    w->setPalette(p);
    return oldColor;
}

void DialogSettings::error(const QString &str, QWidget* w)
{
    if( mLastErrorWidget ) {
        setColor(mLastErrorWidget, mLastErrorColor);
    }

    mLastErrorWidget = w;
    mLastErrorColor = setColor(w, ERROR_COLOR);

    ui->labelError->setText(str);

    w->setFocus();
}

DialogSettings::~DialogSettings()
{
    delete ui;
}



bool DialogSettings::checkValues()
{
    QRegularExpressionMatch match;

    if( mIsExternal ) {
        QUrl restURL = ui->editRestURL->text();
        if( !restURL.isValid() ){
            error( "Wrong Rest URL!", ui->editAppId );
            return false;
        }else {
            setColor(ui->editRestURL, OK_COLOR);
        }

        QUrl mqttAddr = ui->editMqttAddress->text();
        if( !mqttAddr.isValid() ){
            error( "Wrong Rest URL!", ui->editMqttAddress );
            return false;
        }else {
            setColor(ui->editMqttAddress, OK_COLOR);
        }
    }

    match = mRegexProfileId.match(ui->editAppId->text());
    if( !match.hasMatch() ) {
        error( "Wrong App ID format", ui->editAppId );
        return false;
    }else {
        setColor(ui->editAppId, OK_COLOR);
    }

    match = mRegexProfileId.match(ui->editTenantId->text());
    if( !match.hasMatch() ) {
        error( "Wrong Tenant Id", ui->editTenantId );
        return false;
    }else {
        setColor(ui->editTenantId, OK_COLOR);
    }

    match = mRegexProfileId.match(ui->editCollarProfileId->text());
    if( !match.hasMatch() ) {
        error( "Wrong Collar Profile format", ui->editCollarProfileId );
        return false;
    }else {
        setColor(ui->editCollarProfileId, OK_COLOR);
    }

    match = mRegexId.match(ui->editGatewayId->text());
    if( !match.hasMatch() ) {
        error( "Wrong Gateway ID format", ui->editGatewayId );
        return false;
    }else {
        setColor(ui->editGatewayId, OK_COLOR);
    }

    QString apiKey = ui->editApiKey->text();
    match = mRegexKey.match(apiKey);
    if( !match.hasMatch() ) {
        error( "Wrong API Key format", ui->editApiKey );
        return false;
    }else {
        setColor(ui->editApiKey, OK_COLOR);
    }

    QString tenantKey = ui->editTenantKey->text();
    match = mRegexKey.match(tenantKey);
    if( !match.hasMatch() ) {
        error( "Wrong Tenant Key format", ui->editTenantKey );
        return false;
    }else {
        setColor(ui->editTenantKey, OK_COLOR);
    }

    ChirpStackTokenValidator::ValidationResult validatorApiKey = ChirpStackTokenValidator::validateOffline(apiKey);
    if (!validatorApiKey.isValid) {
        error( "Wrong API Key format:" + validatorApiKey.message, ui->editApiKey );
        return false;
    }else {
        setColor(ui->editApiKey, OK_COLOR);
    }

    ChirpStackTokenValidator::ValidationResult validatorTenantKey = ChirpStackTokenValidator::validateOffline(tenantKey);
    if (!validatorTenantKey.isValid) {
        error( "Wrong Tenant Key format:" + validatorTenantKey.message, ui->editTenantKey );
        return false;
    }else {
        setColor(ui->editTenantKey, OK_COLOR);
    }

    ui->labelError->setText("All values are fine!");

    return true;
}


void DialogSettings::on_btnCancel_clicked()
{
    close();
}


void DialogSettings::on_btnOk_clicked()
{
    if( !checkValues() ) {
        return;
    }

    saveSettings();

    gMainWindow->onDlgSettingsChanged();
    close();
}


void DialogSettings::onBtnImportClicked()
{
    QString path = QFileDialog::getOpenFileName(this, "Select ini file", "", tr("Settings (*.ini)"));
    if( path.isEmpty() ) {
        return;
    }

    QSettings import(path, QSettings::IniFormat);

    ui->editAppId->setText(import.value("Chirpstack/appId").toString());
    ui->editTenantId->setText(import.value("Chirpstack/tenantId").toString());
    // ui->editBolusProfileId->setText(import.value("Chirpstack/bolusProfileId").toString());
    ui->editCollarProfileId->setText(import.value("Chirpstack/collarProfileId").toString());
    ui->editGatewayId->setText(import.value("Chirpstack/gatewayId").toString());
    ui->editApiKey->setText(import.value("Chirpstack/apiKey").toString());
    ui->editTenantKey->setText(import.value("Chirpstack/tenantKey").toString());

    if( mIsExternal ) {
        ui->editRestURL->setText(import.value("Chirpstack/apiUrl").toString());
        ui->spinRestPort->setValue(import.value("Chirpstack/apiPort").toInt());
        ui->editMqttAddress->setText(import.value("MQTT/address").toString());
        ui->spinMqttPort->setValue(mSettings.value("MQTT/port").toInt());
    }

    checkValues();
}

