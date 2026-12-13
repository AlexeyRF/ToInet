#include "ui.hpp"
#include "controller.hpp"
#include "config.hpp"
#include "utils.hpp"

#include <QApplication>
#include <QMainWindow>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QLabel>
#include <QStackedWidget>
#include <QScrollArea>
#include <QFrame>
#include <QComboBox>
#include <QSpinBox>
#include <QTimer>
#include <QPainter>
#include <QPen>
#include <QBrush>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QWidgetAction>
#include <QAction>
#include <QIcon>
#include <QMessageBox>
#include <QCloseEvent>
#include <QMouseEvent>
#include <QMetaObject>
#include <shellapi.h>
#include <dwmapi.h>
#include <cmath>
#include <map>
#include <vector>
#include <functional>

#pragma comment(lib, "dwmapi.lib")

namespace {

static QString QS(const std::wstring& w) {
    return QString::fromStdWString(w);
}

static QString QT(const wchar_t* ru, const wchar_t* en, const wchar_t* fr = nullptr) {
    return QS(utils::T(ru, en, fr));
}

static void LaunchBin(const wchar_t* exeName) {
    std::wstring path = utils::GetBaseDir() + L"\\bin\\" + exeName;
    if (utils::FileExistsW(path)) {
        PROCESS_INFORMATION pi = {};
        utils::StartProcess(path, {}, utils::GetBaseDir(), false, pi);
        if (pi.hProcess) CloseHandle(pi.hProcess);
        if (pi.hThread) CloseHandle(pi.hThread);
    }
}

static void OpenTgLink(const std::wstring& uri) {
    ShellExecuteW(nullptr, L"open", uri.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

static void OpenEvpnBlacklist() {
    std::wstring dir = utils::GetBaseDir() + L"\\evpn";
    CreateDirectoryW(dir.c_str(), nullptr);
    std::wstring blPath = dir + L"\\blacklist.json";
    if (!utils::FileExistsW(blPath)) {
        utils::WriteFileUtf8(blPath, "[]");
    }
    ShellExecuteW(nullptr, L"open", blPath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

static std::wstring FindTelegramIconPath() {
    std::wstring base = utils::GetBaseDir();
    const wchar_t* dirs[] = { L"\\ui\\", L"\\data\\" };
    const wchar_t* names[] = { L"telegram.jpg", L"telegram.jpeg", L"telegram.png" };
    for (const wchar_t* d : dirs) {
        for (const wchar_t* n : names) {
            std::wstring p = base + d + n;
            if (utils::FileExistsW(p)) return p;
        }
    }
    return L"";
}

// Forward declarations for tray/window coordination
static QApplication* g_app = nullptr;
class MainWindow;
static MainWindow* g_win = nullptr;
static QSystemTrayIcon* g_tray = nullptr;
static QMenu* g_trayMenu = nullptr;
static QTimer* g_timer = nullptr;
static bool g_simpleMode = true;
static void RebuildTrayMenu();

struct PipOption {
    const char* val;
    QString label;
};

static std::vector<PipOption> GetPipOptions(const json::Value& cfg) {
    int sshPortVal = cfg.getInt("ssh_socks_port", 1770);
    return {
        { "none", QT(L"Нет (Отключено)", L"None (Disabled)", L"Aucun (Désactivé)") },
        { "byedpi", "zDPI (1781)" },
        { "tor", "Tor (9853)" },
        { "opera", "Opera Proxy (1785)" },
        { "ssh", QString("SSH (%1)").arg(sshPortVal) },
        { "vless", "VLESS (1790)" }
    };
}

static std::string GetCurrentPipProvider(const json::Value& cfg) {
    std::string curPip = cfg.getString("pip_provider", "");
    if (curPip.empty()) {
        if (cfg.getBool("byedpi_pip_enabled", false)) {
            curPip = cfg.getBool("byedpi_pip_use_tor", false) ? "tor" : "byedpi";
        } else {
            curPip = "none";
        }
    }
    return curPip;
}

static void ApplyPipProvider(const std::string& prov) {
    auto& ctrl = controller::ServiceController::Instance();
    ctrl.config["pip_provider"] = prov;
    if (prov == "none") {
        ctrl.config["byedpi_pip_enabled"] = false;
        ctrl.config["byedpi_pip_use_tor"] = false;
        managers::ClearPipProxy();
        ctrl.pipByeDpi.Stop();
    } else if (prov == "byedpi") {
        ctrl.config["byedpi_pip_enabled"] = true;
        ctrl.config["byedpi_pip_use_tor"] = false;
        ctrl.pipByeDpi.Start();
        managers::SetPipProxy("http://127.0.0.1:1781");
    } else if (prov == "tor") {
        ctrl.config["byedpi_pip_enabled"] = true;
        ctrl.config["byedpi_pip_use_tor"] = true;
        managers::SetPipProxy("socks5://127.0.0.1:9853");
    } else if (prov == "opera") {
        ctrl.config["byedpi_pip_enabled"] = true;
        managers::SetPipProxy("http://127.0.0.1:1785");
    } else if (prov == "ssh") {
        ctrl.config["byedpi_pip_enabled"] = true;
        int p = ctrl.config.getInt("ssh_socks_port", 1770);
        managers::SetPipProxy("socks5://127.0.0.1:" + std::to_string(p));
    } else if (prov == "vless") {
        ctrl.config["byedpi_pip_enabled"] = true;
        managers::SetPipProxy("socks5://127.0.0.1:1790");
    }
    config::SaveConfig(ctrl.config);
}

class PowerButton : public QPushButton {
public:
    explicit PowerButton(QWidget* parent = nullptr) : QPushButton(parent) {
        setFixedSize(130, 130);
        setCursor(Qt::PointingHandCursor);
        connect(&timer_, &QTimer::timeout, this, [this]() {
            animPhase_ += 0.09;
            if (animPhase_ > 6.283) animPhase_ = 0.0;
            update();
        });
    }

    QString state() const { return state_; }

    void setState(const QString& st) {
        if (state_ == st) return;
        state_ = st;
        if (state_ == "starting") {
            if (!timer_.isActive()) timer_.start(40);
        } else {
            if (timer_.isActive()) timer_.stop();
        }
        update();
    }

protected:
    void enterEvent(QEnterEvent* e) override { hover_ = true; update(); QPushButton::enterEvent(e); }
    void leaveEvent(QEvent* e) override { hover_ = false; update(); QPushButton::leaveEvent(e); }

    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        double cx = width() / 2.0;
        double cy = height() / 2.0;
        double radius = 55.0;

        QColor bg, ring, icon, glow;
        if (state_ == "on") {
            bg = hover_ ? QColor("#138747") : QColor("#107C41");
            ring = QColor("#0F7B0F");
            icon = QColor("#FFFFFF");
            glow = QColor(16, 124, 65, hover_ ? 80 : 50);
        } else if (state_ == "starting") {
            double pulse = (std::sin(animPhase_) + 1.0) / 2.0;
            bg = QColor("#CA5010");
            ring = QColor("#E9641D");
            icon = QColor("#FFFFFF");
            glow = QColor(202, 80, 16, int(35 + 55 * pulse));
        } else {
            bg = hover_ ? QColor("#353535") : QColor("#2b2b2b");
            ring = QColor("#3c3c3c");
            icon = QColor("#cccccc");
            glow = QColor(0, 0, 0, hover_ ? 65 : 40);
        }

        painter.setPen(Qt::NoPen);
        painter.setBrush(QBrush(glow));
        painter.drawEllipse(QPointF(cx, cy), radius + 5, radius + 5);

        painter.setPen(QPen(ring, 4));
        painter.setBrush(QBrush(bg));
        painter.drawEllipse(QPointF(cx, cy), radius, radius);

        painter.setPen(QPen(icon, 5.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        double rIcon = 20.0;
        QRectF arcRect(cx - rIcon, cy - rIcon, rIcon * 2, rIcon * 2);
        painter.drawArc(arcRect, 120 * 16, 300 * 16);
        painter.drawLine(QPointF(cx, cy - rIcon - 4), QPointF(cx, cy - 1));
    }

private:
    QString state_ = "off";
    bool hover_ = false;
    double animPhase_ = 0.0;
    QTimer timer_;
};

class Win11LinearProgress : public QWidget {
public:
    explicit Win11LinearProgress(QWidget* parent = nullptr) : QWidget(parent) {
        setFixedHeight(3);
        connect(&timer_, &QTimer::timeout, this, [this]() {
            pos_ += 0.02;
            if (pos_ > 1.35) pos_ = -0.35;
            update();
        });
        hide();
    }

    void start() {
        running_ = true;
        show();
        if (!timer_.isActive()) timer_.start(16);
    }

    void stop() {
        running_ = false;
        timer_.stop();
        hide();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        if (!running_) return;
        QPainter p(this);
        int w = width();
        int h = height();
        p.fillRect(0, 0, w, h, QColor("#202020"));
        int barLen = int(w * 0.35);
        int x = int(pos_ * w);
        p.fillRect(x, 0, barLen, h, QColor("#0078D4"));
    }

private:
    double pos_ = -0.35;
    bool running_ = false;
    QTimer timer_;
};

class CardRow : public QFrame {
public:
    CardRow(const QString& title, const QString& desc, QWidget* controlWidget, QWidget* parent = nullptr)
        : QFrame(parent) {
        setStyleSheet(R"(
            CardRow {
                background-color: #2b2b2b;
                border: 1px solid #383838;
                border-radius: 8px;
            }
            CardRow:hover {
                background-color: #323232;
                border-color: #484848;
            }
        )");
        auto* lay = new QHBoxLayout(this);
        lay->setContentsMargins(10, 6, 10, 6);
        lay->setSpacing(10);

        auto* textCol = new QVBoxLayout();
        textCol->setSpacing(2);

        auto* tLbl = new QLabel(title);
        tLbl->setFont(QFont("Segoe UI Variable Text", 9, QFont::Bold));
        tLbl->setStyleSheet("color: #FFFFFF; background: transparent; border: none;");
        textCol->addWidget(tLbl);

        if (!desc.isEmpty()) {
            auto* dLbl = new QLabel(desc);
            dLbl->setFont(QFont("Segoe UI Variable Text", 8));
            dLbl->setStyleSheet("color: #9d9d9d; background: transparent; border: none;");
            dLbl->setWordWrap(true);
            textCol->addWidget(dLbl);
        }

        lay->addLayout(textCol, 1);

        if (controlWidget) {
            if (controlWidget->metaObject()->className() == QString("QWidget") ||
                qobject_cast<QFrame*>(controlWidget)) {
                controlWidget->setStyleSheet("background: transparent; border: none;");
            }
            auto* ctrlLay = new QVBoxLayout();
            ctrlLay->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            ctrlLay->addWidget(controlWidget);
            lay->addLayout(ctrlLay, 0);
        }
    }
};

struct ProviderCardRefs {
    QFrame* card = nullptr;
    QLabel* titleLbl = nullptr;
    QLabel* portLbl = nullptr;
    QLabel* descLbl = nullptr;
};

class MainWindow : public QMainWindow {
public:
    MainWindow() {
        setWindowTitle("ToInet");
        resize(590, 610);
        setMinimumSize(530, 550);

        std::wstring icoPath = utils::GetBaseDir() + L"\\icon.ico";
        if (utils::FileExistsW(icoPath)) {
            setWindowIcon(QIcon(QS(icoPath)));
        }

        setStyleSheet(R"(
            QMainWindow { background-color: #202020; }
            QWidget { background-color: transparent; color: #FFFFFF; font-family: 'Segoe UI Variable Text', 'Segoe UI', Arial, sans-serif; }
            QStackedWidget { background-color: #202020; }
            QScrollArea { border: none; background-color: #202020; }
            QScrollBar:vertical { width: 6px; background: #202020; margin: 0px; }
            QScrollBar::handle:vertical { background: #484848; border-radius: 3px; min-height: 24px; }
            QScrollBar::handle:vertical:hover { background: #606060; }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; background: none; }
            QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; }
        )");

        HWND hwnd = (HWND)winId();
        BOOL valTrue = TRUE;
        DwmSetWindowAttribute(hwnd, 20, &valTrue, sizeof(valTrue));
        DwmSetWindowAttribute(hwnd, 19, &valTrue, sizeof(valTrue));
        COLORREF cap = 0x00202020;
        DwmSetWindowAttribute(hwnd, 35, &cap, sizeof(cap));
        int corner = 2;
        DwmSetWindowAttribute(hwnd, 33, &corner, sizeof(corner));

        stacked_ = new QStackedWidget(this);
        setCentralWidget(stacked_);

        auto& sc = controller::ServiceController::Instance();
        if (sc.IsEasyMode()) {
            setWindowTitle("ToInet (Easy)");
            resize(460, 520);
            setMinimumSize(420, 480);
            easyView_ = new QWidget();
            stacked_->addWidget(easyView_);
            buildEasyView();
            stacked_->setCurrentWidget(easyView_);
            updateEasyUiState();
            return;
        }

        connectView_ = new QWidget();
        providerView_ = new QWidget();
        settingsView_ = new QWidget();

        stacked_->addWidget(connectView_);
        stacked_->addWidget(providerView_);
        stacked_->addWidget(settingsView_);

        buildConnectView();
        buildProviderView();
        buildSettingsView();

        updateUiState();
    }

    void setStatus(const QString& text) {
        if (!powerBtn_) return;
        auto& sc = controller::ServiceController::Instance();
        if (text.contains("VPN Включен") || text.contains("Подключено") || text.contains("Connected") || text.contains("Connecté")) {
            powerBtn_->setState("on");
            statusDesc_->setText(QT(L"Соединение защищено", L"Connection secured", L"Connexion sécurisée"));
            statusDesc_->setStyleSheet("color: #107C41; font-weight: bold; background: transparent;");
            progressBar_->stop();

            QString curMode = QString::fromStdString(sc.GetModeType()).toUpper();
            statusChip_->setText(QT(L"Подключено", L"Connected", L"Connecté") + " • " + curMode);
            statusChip_->setStyleSheet(R"(
                QLabel {
                    background-color: #2b2b2b;
                    color: #107C41;
                    border: 1px solid #107C41;
                    border-radius: 12px;
                    padding: 4px 16px;
                }
            )");
        } else if (text.contains("VPN Выключен") || text.contains("Отключено") || text.contains("Disconnected") || text.contains("Déconnecté")) {
            powerBtn_->setState("off");
            statusDesc_->setText(QT(L"Нажмите для подключения", L"Click to connect", L"Cliquez pour connecter"));
            statusDesc_->setStyleSheet("color: #9d9d9d; background: transparent;");
            progressBar_->stop();
            if (evpnSwitchBtn_) evpnSwitchBtn_->hide();
            if (evpnBanBtn_) evpnBanBtn_->hide();

            statusChip_->setText(QT(L"Отключено", L"Disconnected", L"Déconnecté"));
            statusChip_->setStyleSheet(R"(
                QLabel {
                    background-color: #2b2b2b;
                    color: #9d9d9d;
                    border: 1px solid #383838;
                    border-radius: 12px;
                    padding: 4px 16px;
                }
            )");
        } else {
            powerBtn_->setState("starting");
            statusDesc_->setText(text);
            statusDesc_->setStyleSheet("color: #CA5010; background: transparent;");
            progressBar_->start();

            statusChip_->setText(QT(L"Подключение...", L"Connecting...", L"Connexion..."));
            statusChip_->setStyleSheet(R"(
                QLabel {
                    background-color: #2b2b2b;
                    color: #CA5010;
                    border: 1px solid #CA5010;
                    border-radius: 12px;
                    padding: 4px 16px;
                }
            )");
        }
    }

    void showError(const QString& text) {
        if (errorLabel_) errorLabel_->setText(text);
    }

    void retranslateUi() {
        auto& sc = controller::ServiceController::Instance();
        if (sc.IsEasyMode()) return;

        QWidget* curr = stacked_->currentWidget();
        bool wasSettings = (curr == settingsView_);
        bool wasProvider = (curr == providerView_);

        if (btnProvider_) btnProvider_->setText(QT(L"VPN Провайдер", L"VPN Providers", L"Fournisseurs VPN"));
        if (btnSettings_) btnSettings_->setText(QT(L"Настройки", L"Settings", L"Paramètres"));
        if (torSwitchBtn_) torSwitchBtn_->setText(QT(L"Сменить узел Tor", L"New Tor Circuit", L"Changer de circuit Tor"));
        if (evpnSwitchBtn_) evpnSwitchBtn_->setText(QT(L"Сменить сервер EVPN", L"Switch EVPN Server", L"Changer de serveur EVPN"));
        if (evpnBanBtn_) evpnBanBtn_->setText(QT(L"В Ч/С", L"Blacklist", L"Bloquer"));

        stacked_->removeWidget(settingsView_);
        settingsView_->deleteLater();
        settingsView_ = new QWidget();
        stacked_->insertWidget(2, settingsView_);
        buildSettingsView();

        stacked_->removeWidget(providerView_);
        providerView_->deleteLater();
        providerView_ = new QWidget();
        stacked_->insertWidget(1, providerView_);
        buildProviderView();

        if (wasSettings) stacked_->setCurrentWidget(settingsView_);
        else if (wasProvider) stacked_->setCurrentWidget(providerView_);
        else stacked_->setCurrentWidget(connectView_);

        lastStyledMode_.clear();
        lastStatusText_.clear();
        updateUiState();
    }

    void updateEasyUiState() {
        auto& sc = controller::ServiceController::Instance();
        if (!easyPowerBtn_) return;
        bool on = sc.IsProxyEnabled();
        easyPowerBtn_->setState(on ? "on" : "off");
        if (on) {
            easyStatusChip_->setText(QT(L"Подключено", L"Connected"));
            easyStatusChip_->setStyleSheet(R"(
                QLabel {
                    background-color: #163322;
                    color: #6CCB5F;
                    border: 1px solid #2b6640;
                    border-radius: 12px;
                    padding: 6px 14px;
                }
            )");
        } else {
            easyStatusChip_->setText(QT(L"Отключено", L"Disconnected"));
            easyStatusChip_->setStyleSheet(R"(
                QLabel {
                    background-color: #2b2b2b;
                    color: #9d9d9d;
                    border: 1px solid #383838;
                    border-radius: 12px;
                    padding: 6px 14px;
                }
            )");
        }
        bool zdpiOn = sc.byedpi.IsRunning();
        easyZdpiLabel_->setText(zdpiOn ? QT(L"zDPI: активен (порт 1780)", L"zDPI: active (port 1780)")
                                       : QT(L"zDPI: ожидание запуска", L"zDPI: waiting to start"));
    }

    void updateUiState() {
        auto& sc = controller::ServiceController::Instance();
        if (sc.IsEasyMode()) {
            updateEasyUiState();
            return;
        }

        bool proxyActive = sc.IsProxyEnabled();
        QString statusText = proxyActive ? QT(L"Подключено", L"Connected", L"Connecté")
                                         : QT(L"Отключено", L"Disconnected", L"Déconnecté");
        std::string curModeStr = sc.GetModeType();

        if (lastStatusText_ != statusText || lastStatusMode_ != curModeStr) {
            lastStatusText_ = statusText;
            lastStatusMode_ = curModeStr;
            setStatus(statusText);
        } else if (proxyActive && powerBtn_ && powerBtn_->state() != "on") {
            powerBtn_->setState("on");
        }

        updateMiniControls(bdRestartBtn_, bdToggleBtn_, sc.byedpi.IsRunning());
        updateMiniControls(torRestartBtn_, torToggleBtn_, sc.tor.IsRunning());
        updateMiniControls(operaRestartBtn_, operaToggleBtn_, sc.opera.IsRunning());
        updateMiniControls(sshRestartBtn_, sshToggleBtn_, sc.ssh.IsRunning());
        updateMiniControls(vlessRestartBtn_, vlessToggleBtn_, sc.vless.IsRunning() || sc.evpn.IsRunning());
        updateMiniControls(tgwsRestartBtn_, tgwsToggleBtn_, sc.tgws.IsRunning());
        updateMiniControls(gatikRestartBtn_, gatikToggleBtn_, sc.tgws.IsGatikRunning());

        if (proxToggleBtn_) {
            bool interceptorOn = false;
            if (curModeStr == "tun") {
                interceptorOn = sc.modeMgr.IsTunRunning();
                if (interceptorProxiBtn_) interceptorProxiBtn_->setVisible(false);
                if (interceptorTunBtn_) interceptorTunBtn_->setVisible(true);
                if (interceptorRulesBtn_) interceptorRulesBtn_->setVisible(true);
                if (interceptorCard_.titleLbl) interceptorCard_.titleLbl->setText(QT(L"Сетевой перехват (Sing-box TUN)", L"Network Interception (Sing-box TUN)"));
                if (interceptorCard_.descLbl) interceptorCard_.descLbl->setText(QT(
                    L"Глобальная маршрутизация системы и приложений через Sing-box TUN по правилам Toinet.ppx.",
                    L"Global system and application routing via Sing-box TUN with Toinet.ppx rules."));
                proxToggleBtn_->setToolTip(interceptorOn ? QT(L"Остановить Sing-box TUN", L"Stop Sing-box TUN")
                                                         : QT(L"Запустить Sing-box TUN", L"Start Sing-box TUN"));
                if (proxRestartBtn_) proxRestartBtn_->setToolTip(QT(L"Перезапустить Sing-box TUN", L"Restart Sing-box TUN"));
            } else if (curModeStr == "empty") {
                interceptorOn = sc.modeMgr.IsProxifierRunning();
                if (interceptorProxiBtn_) interceptorProxiBtn_->setVisible(true);
                if (interceptorTunBtn_) interceptorTunBtn_->setVisible(false);
                if (interceptorRulesBtn_) interceptorRulesBtn_->setVisible(true);
                if (interceptorCard_.titleLbl) interceptorCard_.titleLbl->setText(QT(L"Внешний проксификатор (Proxifier)", L"External Proxifier (Proxifier)"));
                if (interceptorCard_.descLbl) interceptorCard_.descLbl->setText(QT(
                    L"Маршрутизация приложений через сторонний Proxifier.exe по профилю Toinet.ppx.",
                    L"Application routing via external Proxifier.exe with Toinet.ppx profile."));
                proxToggleBtn_->setToolTip(interceptorOn ? QT(L"Остановить Proxifier", L"Stop Proxifier")
                                                         : QT(L"Запустить Proxifier", L"Start Proxifier"));
                if (proxRestartBtn_) proxRestartBtn_->setToolTip(QT(L"Перезапустить Proxifier", L"Restart Proxifier"));
            } else {
                interceptorOn = sc.modeMgr.IsInetcplActive();
                if (interceptorProxiBtn_) interceptorProxiBtn_->setVisible(false);
                if (interceptorTunBtn_) interceptorTunBtn_->setVisible(true);
                if (interceptorRulesBtn_) interceptorRulesBtn_->setVisible(true);
                if (interceptorCard_.titleLbl) interceptorCard_.titleLbl->setText(QT(L"Системный перехват и фильтрация", L"System Redirection & Filtering"));
                if (interceptorCard_.descLbl) interceptorCard_.descLbl->setText(QT(
                    L"Маршрутизация приложений и хостов через Toinet.ppx с гибкой фильтрацией.",
                    L"Application and hostname routing via Toinet.ppx with flexible filtering rules."));
                proxToggleBtn_->setToolTip(interceptorOn ? QT(L"Отключить перехват", L"Disable Redirection")
                                                         : QT(L"Включить перехват", L"Enable Redirection"));
                if (proxRestartBtn_) proxRestartBtn_->setToolTip(QT(L"Перезапустить", L"Restart"));
            }
            updateMiniControls(proxRestartBtn_, proxToggleBtn_, interceptorOn);
        }

        bool torActive = sc.tor.IsRunning();
        bool evpnActive = sc.evpn.IsRunning();
        if (torSwitchBtn_) torSwitchBtn_->setVisible(torActive);

        if (vlessCard_.card) vlessCard_.card->setVisible(curModeStr == "evpn");
        if (evpnSwitchBtn_) evpnSwitchBtn_->setVisible(curModeStr == "evpn" && evpnActive);
        if (evpnBanBtn_) evpnBanBtn_->setVisible(curModeStr == "evpn" && evpnActive);

        if (pipCombo_) {
            std::string curPip = GetCurrentPipProvider(sc.config);
            int curIdx = pipCombo_->currentIndex();
            if (curIdx < 0 || pipCombo_->itemData(curIdx).toString().toStdString() != curPip) {
                pipCombo_->blockSignals(true);
                for (int i = 0; i < pipCombo_->count(); ++i) {
                    if (pipCombo_->itemData(i).toString().toStdString() == curPip) {
                        pipCombo_->setCurrentIndex(i);
                        break;
                    }
                }
                pipCombo_->blockSignals(false);
            }
        }

        if (lastStyledMode_ != curModeStr) {
            lastStyledMode_ = curModeStr;
            if (modeDescLabel_) {
                if (curModeStr == "empty") {
                    modeDescLabel_->setText(QT(
                        L"Локальные порты. Сетевые параметры Windows не изменяются (для ручной настройки).",
                        L"Local ports. Windows system network settings are untouched (for manual configuration).",
                        L"Ports locaux. Les paramètres réseau de Windows restent inchangés (configuration manuelle)."));
                } else if (curModeStr == "inetcpl") {
                    modeDescLabel_->setText(QT(
                        L"Системный прокси Windows с автофильтрацией по правилам (YouTube/Discord через zDPI, Telegram через Tor и др.).",
                        L"System proxy for Windows (browsers Chrome, Edge, etc. route through proxy).",
                        L"Proxy système Windows (Chrome, Edge, etc. passent par le proxy)."));
                } else if (curModeStr == "tun") {
                    modeDescLabel_->setText(QT(
                        L"Глобальный сетевой перехват трафика системы (игры, Discord и др.) через Sing-box TUN.",
                        L"Global system network traffic interception (games, Discord, etc.) via Sing-box TUN.",
                        L"Interception globale du trafic système (jeux, Discord, etc.) via Sing-box TUN."));
                } else if (curModeStr == "evpn") {
                    modeDescLabel_->setText(QT(
                        L"Глобальное подключение через пул VLESS Reality серверов с автопереключением узлов.",
                        L"Global VPN connection through pool of VLESS Reality servers with auto-failover.",
                        L"Connexion globale via un pool de serveurs VLESS Reality avec basculement automatique."));
                }
            }

            for (auto& kv : modeChips_) {
                if (kv.first == curModeStr) {
                    kv.second->setStyleSheet(R"(
                        QPushButton {
                            background-color: #005FB8;
                            color: #FFFFFF;
                            border: 1px solid #005FB8;
                            border-radius: 6px;
                            font-weight: bold;
                        }
                        QPushButton:hover { background-color: #0078D4; }
                    )");
                } else {
                    kv.second->setStyleSheet(R"(
                        QPushButton {
                            background-color: #2d2d2d;
                            color: #cccccc;
                            border: 1px solid #3c3c3c;
                            border-radius: 6px;
                            font-weight: bold;
                        }
                        QPushButton:hover { background-color: #383838; color: #FFFFFF; }
                    )");
                }
            }
        }
    }

protected:
    void closeEvent(QCloseEvent* e) override {
        if (controller::ServiceController::Instance().IsEasyMode()) {
            controller::ServiceController::Instance().ExitApp();
            e->accept();
        } else {
            hide();
            e->ignore();
        }
    }

private:
    void updateMiniControls(QPushButton* restartBtn, QPushButton* toggleBtn, bool isRunning) {
        if (restartBtn) restartBtn->setVisible(isRunning);
        if (!toggleBtn) return;
        if (isRunning) {
            toggleBtn->setText("■");
            toggleBtn->setToolTip(QT(L"Остановить", L"Stop", L"Arreter"));
            toggleBtn->setStyleSheet(R"(
                QPushButton {
                    background-color: transparent;
                    border: 1px solid transparent;
                    border-radius: 4px;
                    font-size: 14px;
                    font-weight: bold;
                    color: #ff5555;
                    padding: 0px;
                }
                QPushButton:hover {
                    background-color: rgba(255, 85, 85, 0.18);
                    border: 1px solid rgba(255, 85, 85, 0.4);
                }
                QPushButton:pressed { background-color: rgba(255, 85, 85, 0.28); }
            )");
        } else {
            toggleBtn->setText("▶");
            toggleBtn->setToolTip(QT(L"Запустить", L"Start", L"Demarrer"));
            toggleBtn->setStyleSheet(R"(
                QPushButton {
                    background-color: transparent;
                    border: 1px solid transparent;
                    border-radius: 4px;
                    font-size: 15px;
                    font-weight: bold;
                    color: #55ff55;
                    padding: 0px;
                }
                QPushButton:hover {
                    background-color: rgba(85, 255, 85, 0.18);
                    border: 1px solid rgba(85, 255, 85, 0.4);
                }
                QPushButton:pressed { background-color: rgba(85, 255, 85, 0.28); }
            )");
        }
    }

    QPushButton* makeBackButton(std::function<void()> onClick) {
        auto* btn = new QPushButton("←");
        btn->setFixedSize(32, 32);
        btn->setFont(QFont("Segoe UI Variable Text", 14, QFont::Bold));
        btn->setCursor(Qt::PointingHandCursor);
        btn->setStyleSheet(R"(
            QPushButton {
                background-color: transparent;
                color: #FFFFFF;
                border: none;
                border-radius: 16px;
            }
            QPushButton:hover { background-color: rgba(255, 255, 255, 0.1); }
        )");
        connect(btn, &QPushButton::clicked, this, onClick);
        return btn;
    }

    QPushButton* makeProvBtn(const QString& text, std::function<void()> cb) {
        auto* b = new QPushButton(text);
        b->setCursor(Qt::PointingHandCursor);
        b->setFixedHeight(26);
        b->setStyleSheet(R"(
            QPushButton {
                background-color: #2d2d2d;
                color: #FFFFFF;
                border: 1px solid #3c3c3c;
                border-radius: 5px;
                padding: 2px 8px;
                font-size: 10px;
                font-weight: 600;
            }
            QPushButton:hover { background-color: #383838; border-color: #484848; }
            QPushButton:pressed { background-color: #222222; }
        )");
        connect(b, &QPushButton::clicked, this, cb);
        return b;
    }

    QPushButton* makeMiniBtn(const QString& symbol, const QString& tooltip, std::function<void()> cb) {
        auto* b = new QPushButton(symbol);
        b->setToolTip(tooltip);
        b->setFixedSize(26, 26);
        b->setCursor(Qt::PointingHandCursor);
        b->setStyleSheet(R"(
            QPushButton {
                background-color: transparent;
                border: 1px solid transparent;
                border-radius: 4px;
                font-size: 15px;
                font-weight: bold;
                color: #FFFFFF;
                padding: 0px;
            }
            QPushButton:hover {
                background-color: rgba(255, 255, 255, 0.12);
                border: 1px solid rgba(255, 255, 255, 0.2);
            }
            QPushButton:pressed { background-color: rgba(255, 255, 255, 0.22); }
        )");
        connect(b, &QPushButton::clicked, this, cb);
        return b;
    }

    QPushButton* makeMiniTgBtn(const QString& tooltip, std::function<void()> cb) {
        auto* b = new QPushButton();
        b->setToolTip(tooltip);
        b->setFixedSize(26, 26);
        b->setCursor(Qt::PointingHandCursor);
        std::wstring tgIcon = FindTelegramIconPath();
        if (!tgIcon.empty()) {
            b->setIcon(QIcon(QS(tgIcon)));
            b->setIconSize(QSize(18, 18));
        } else {
            b->setText("✈");
        }
        b->setStyleSheet(R"(
            QPushButton {
                background-color: transparent;
                border: 1px solid transparent;
                border-radius: 4px;
                padding: 0px;
            }
            QPushButton:hover {
                background-color: rgba(255, 255, 255, 0.12);
                border: 1px solid rgba(255, 255, 255, 0.2);
            }
            QPushButton:pressed { background-color: rgba(255, 255, 255, 0.22); }
        )");
        connect(b, &QPushButton::clicked, this, cb);
        return b;
    }

    ProviderCardRefs createProviderCard(const QString& title, const QString& portDesc, const QString& desc,
                                          const std::vector<QPushButton*>& actions,
                                          QPushButton* miniRestart, QPushButton* miniToggle,
                                          QPushButton* miniTg = nullptr) {
        ProviderCardRefs refs;
        auto* card = new QFrame();
        card->setStyleSheet(R"(
            QFrame {
                background-color: #2b2b2b;
                border: 1px solid #383838;
                border-radius: 8px;
                padding: 0px;
            }
            QFrame:hover { border-color: #484848; }
        )");
        auto* cardLay = new QVBoxLayout(card);
        cardLay->setContentsMargins(10, 6, 10, 6);
        cardLay->setSpacing(4);

        auto* topRow = new QHBoxLayout();
        topRow->setContentsMargins(0, 0, 0, 0);
        topRow->setSpacing(6);

        auto* lblTitle = new QLabel(title);
        lblTitle->setFont(QFont("Segoe UI Variable Text", 10, QFont::Bold));
        lblTitle->setStyleSheet("border: none; color: #FFFFFF; background: transparent;");

        auto* lblPort = new QLabel(portDesc);
        lblPort->setFont(QFont("Segoe UI Variable Text", 9));
        lblPort->setStyleSheet("border: none; color: #0078D4; background: transparent; font-weight: bold;");

        topRow->addWidget(lblTitle);
        topRow->addWidget(lblPort);
        topRow->addStretch();

        if (miniTg) topRow->addWidget(miniTg);
        if (miniRestart) topRow->addWidget(miniRestart);
        if (miniToggle) topRow->addWidget(miniToggle);

        cardLay->addLayout(topRow);

        auto* lblDesc = new QLabel(desc);
        lblDesc->setFont(QFont("Segoe UI Variable Text", 8));
        lblDesc->setStyleSheet("border: none; color: #8e8e8e; background: transparent;");
        lblDesc->setWordWrap(true);
        cardLay->addWidget(lblDesc);

        if (!actions.empty()) {
            auto* actRow = new QHBoxLayout();
            actRow->setContentsMargins(0, 2, 0, 0);
            actRow->setSpacing(5);
            for (auto* b : actions) actRow->addWidget(b);
            actRow->addStretch();
            cardLay->addLayout(actRow);
        }

        refs.card = card;
        refs.titleLbl = lblTitle;
        refs.portLbl = lblPort;
        refs.descLbl = lblDesc;
        return refs;
    }

    QPushButton* makeActionBtn(const QString& text, std::function<void()> cb, bool isPrimary = false, bool isDanger = false) {
        auto* btn = new QPushButton(text);
        btn->setCursor(Qt::PointingHandCursor);
        QString bg = "#2d2d2d", hbg = "#383838";
        if (isDanger) { bg = "#C42B1C"; hbg = "#D83B01"; }
        else if (isPrimary) { bg = "#005FB8"; hbg = "#0078D4"; }
        btn->setStyleSheet(QString(R"(
            QPushButton {
                background-color: %1;
                color: #FFFFFF;
                border: 1px solid #3c3c3c;
                border-radius: 6px;
                padding: 6px 14px;
                font-size: 11px;
                font-weight: 600;
            }
            QPushButton:hover { background-color: %2; border-color: #484848; }
            QPushButton:pressed { background-color: #222222; }
        )").arg(bg, hbg));
        connect(btn, &QPushButton::clicked, this, cb);
        return btn;
    }

    void buildConnectView() {
        auto* lay = new QVBoxLayout(connectView_);
        lay->setContentsMargins(24, 16, 24, 0);
        lay->setSpacing(0);

        auto* titleLbl = new QLabel("ToInet");
        titleLbl->setFont(QFont("Segoe UI Variable Text", 22, QFont::Bold));
        titleLbl->setAlignment(Qt::AlignCenter);
        titleLbl->setStyleSheet("color: #FFFFFF; background: transparent;");
        lay->addWidget(titleLbl);

        lay->addSpacing(8);

        auto* chipLay = new QHBoxLayout();
        chipLay->setAlignment(Qt::AlignCenter);
        statusChip_ = new QLabel(QT(L"Отключено", L"Disconnected", L"Déconnecté"));
        statusChip_->setFont(QFont("Segoe UI Variable Text", 9, QFont::Bold));
        statusChip_->setStyleSheet(R"(
            QLabel {
                background-color: #2b2b2b;
                color: #9d9d9d;
                border: 1px solid #383838;
                border-radius: 12px;
                padding: 4px 16px;
            }
        )");
        chipLay->addWidget(statusChip_);
        lay->addLayout(chipLay);

        lay->addStretch(1);

        auto* btnLay = new QHBoxLayout();
        btnLay->setAlignment(Qt::AlignCenter);
        powerBtn_ = new PowerButton();
        connect(powerBtn_, &QPushButton::clicked, this, [this]() {
            if (errorLabel_) errorLabel_->setText("");
            controller::ServiceController::Instance().ToggleAll();
            updateUiState();
            RebuildTrayMenu();
        });
        btnLay->addWidget(powerBtn_);
        lay->addLayout(btnLay);

        lay->addSpacing(8);

        statusDesc_ = new QLabel(QT(L"Нажмите для подключения", L"Click to connect", L"Cliquez pour connecter"));
        statusDesc_->setFont(QFont("Segoe UI Variable Text", 11));
        statusDesc_->setAlignment(Qt::AlignCenter);
        statusDesc_->setStyleSheet("color: #9d9d9d; background: transparent;");
        lay->addWidget(statusDesc_);

        lay->addSpacing(8);

        auto* nextLay = new QHBoxLayout();
        nextLay->setAlignment(Qt::AlignCenter);
        nextLay->setSpacing(10);

        const char* switchStyle = R"(
            QPushButton {
                background-color: #2b2b2b;
                color: #FFFFFF;
                border: 1px solid #383838;
                border-radius: 6px;
                padding: 0 16px;
            }
            QPushButton:hover { background-color: #353535; border-color: #0078D4; }
            QPushButton:pressed { background-color: #222222; }
        )";

        torSwitchBtn_ = new QPushButton(QT(L"Сменить узел Tor", L"New Tor Circuit", L"Changer de circuit Tor"));
        torSwitchBtn_->setFixedHeight(34);
        torSwitchBtn_->setFont(QFont("Segoe UI Variable Text", 9, QFont::Bold));
        torSwitchBtn_->setCursor(Qt::PointingHandCursor);
        torSwitchBtn_->setStyleSheet(switchStyle);
        connect(torSwitchBtn_, &QPushButton::clicked, this, []() {
            controller::ServiceController::Instance().tor.NewCircuit();
        });
        torSwitchBtn_->hide();
        nextLay->addWidget(torSwitchBtn_);

        evpnSwitchBtn_ = new QPushButton(QT(L"Сменить сервер EVPN", L"Switch EVPN Server", L"Changer de serveur EVPN"));
        evpnSwitchBtn_->setFixedHeight(34);
        evpnSwitchBtn_->setFont(QFont("Segoe UI Variable Text", 9, QFont::Bold));
        evpnSwitchBtn_->setCursor(Qt::PointingHandCursor);
        evpnSwitchBtn_->setStyleSheet(switchStyle);
        connect(evpnSwitchBtn_, &QPushButton::clicked, this, []() {
            auto& sc = controller::ServiceController::Instance();
            if (sc.evpn.IsRunning()) sc.evpn.NextServer();
        });
        evpnSwitchBtn_->hide();
        nextLay->addWidget(evpnSwitchBtn_);

        evpnBanBtn_ = new QPushButton(QT(L"В Ч/С", L"Blacklist", L"Bloquer"));
        evpnBanBtn_->setFixedHeight(34);
        evpnBanBtn_->setFont(QFont("Segoe UI Variable Text", 9, QFont::Bold));
        evpnBanBtn_->setCursor(Qt::PointingHandCursor);
        evpnBanBtn_->setStyleSheet(R"(
            QPushButton {
                background-color: #2b2b2b;
                color: #FFFFFF;
                border: 1px solid #383838;
                border-radius: 6px;
                padding: 0 16px;
            }
            QPushButton:hover { background-color: #3b2222; border-color: #D13438; color: #FFAAAA; }
            QPushButton:pressed { background-color: #201010; }
        )");
        connect(evpnBanBtn_, &QPushButton::clicked, this, [this]() {
            auto& sc = controller::ServiceController::Instance();
            if (sc.evpn.IsRunning()) {
                sc.evpn.BlacklistCurrentServer();
                updateUiState();
            }
        });
        evpnBanBtn_->hide();
        nextLay->addWidget(evpnBanBtn_);

        lay->addLayout(nextLay);

        errorLabel_ = new QLabel("");
        errorLabel_->setFont(QFont("Segoe UI Variable Text", 9));
        errorLabel_->setAlignment(Qt::AlignCenter);
        errorLabel_->setStyleSheet("color: #FF5555; background: transparent;");
        errorLabel_->setWordWrap(true);
        lay->addWidget(errorLabel_);

        lay->addStretch(1);

        auto* bottomLay = new QHBoxLayout();
        bottomLay->setSpacing(16);

        const char* tonalQss = R"(
            QPushButton {
                background-color: #2b2b2b;
                color: #FFFFFF;
                border: 1px solid #383838;
                border-radius: 8px;
                font-family: 'Segoe UI Variable Text', 'Segoe UI';
                font-size: 13px;
                font-weight: 600;
                padding: 10px;
            }
            QPushButton:hover { background-color: #353535; border-color: #4c4c4c; }
            QPushButton:pressed { background-color: #222222; border-color: #333333; }
        )";

        btnProvider_ = new QPushButton(QT(L"VPN Провайдер", L"VPN Providers", L"Fournisseurs VPN"));
        btnProvider_->setFixedHeight(38);
        btnProvider_->setCursor(Qt::PointingHandCursor);
        btnProvider_->setStyleSheet(tonalQss);
        connect(btnProvider_, &QPushButton::clicked, this, [this]() {
            stacked_->setCurrentWidget(providerView_);
            updateUiState();
        });

        btnSettings_ = new QPushButton(QT(L"Настройки", L"Settings", L"Paramètres"));
        btnSettings_->setFixedHeight(38);
        btnSettings_->setCursor(Qt::PointingHandCursor);
        btnSettings_->setStyleSheet(tonalQss);
        connect(btnSettings_, &QPushButton::clicked, this, [this]() {
            stacked_->setCurrentWidget(settingsView_);
            updateUiState();
        });

        bottomLay->addWidget(btnProvider_, 1);
        bottomLay->addWidget(btnSettings_, 1);
        lay->addLayout(bottomLay);

        lay->addSpacing(6);
        progressBar_ = new Win11LinearProgress();
        lay->addWidget(progressBar_);
    }

    void buildProviderView() {
        auto& sc = controller::ServiceController::Instance();
        auto* lay = new QVBoxLayout(providerView_);
        lay->setContentsMargins(20, 16, 20, 16);
        lay->setSpacing(10);

        auto* header = new QHBoxLayout();
        auto* backBtn = makeBackButton([this]() {
            stacked_->setCurrentWidget(connectView_);
            updateUiState();
        });
        auto* headerTitle = new QLabel(QT(L"VPN Провайдер", L"VPN Provider"));
        headerTitle->setFont(QFont("Segoe UI Variable Text", 15, QFont::Bold));
        headerTitle->setStyleSheet("color: #FFFFFF; background: transparent;");
        header->addWidget(backBtn);
        header->addWidget(headerTitle);
        header->addStretch();
        lay->addLayout(header);

        auto* scroll = new QScrollArea();
        scroll->setWidgetResizable(true);
        scroll->setStyleSheet("border: none; background-color: #202020;");
        scroll->viewport()->setStyleSheet("background-color: #202020; border: none;");

        auto* content = new QWidget();
        content->setStyleSheet("background-color: #202020;");
        auto* cLay = new QVBoxLayout(content);
        cLay->setContentsMargins(2, 2, 8, 2);
        cLay->setSpacing(8);

        // Card 1: Routing Mode Selection
        auto* modeCard = new QFrame();
        modeCard->setStyleSheet(R"(
            QFrame {
                background-color: #2b2b2b;
                border: 1px solid #383838;
                border-radius: 8px;
                padding: 0px;
            }
        )");
        auto* mcLay = new QVBoxLayout(modeCard);
        mcLay->setContentsMargins(10, 6, 10, 6);
        mcLay->setSpacing(4);

        auto* mcTitle = new QLabel(QT(L"Режим маршрутизации", L"Routing Mode"));
        mcTitle->setFont(QFont("Segoe UI Variable Text", 10, QFont::Bold));
        mcTitle->setStyleSheet("border: none; color: #FFFFFF; background: transparent;");
        mcLay->addWidget(mcTitle);

        auto* modesBtnLay = new QHBoxLayout();
        modesBtnLay->setSpacing(6);
        modeChips_.clear();
        for (const char* mName : { "EMPTY", "INETCPL", "TUN", "EVPN" }) {
            auto* btn = new QPushButton(mName);
            btn->setFixedHeight(28);
            btn->setFont(QFont("Segoe UI Variable Text", 9, QFont::Bold));
            btn->setCursor(Qt::PointingHandCursor);
            std::string mLower = utils::ToLowerA(mName);
            connect(btn, &QPushButton::clicked, this, [this, mLower]() {
                controller::ServiceController::Instance().SetModeType(mLower);
                updateUiState();
                RebuildTrayMenu();
            });
            modeChips_[mLower] = btn;
            modesBtnLay->addWidget(btn);
        }
        mcLay->addLayout(modesBtnLay);

        modeDescLabel_ = new QLabel("");
        modeDescLabel_->setFont(QFont("Segoe UI Variable Text", 8));
        modeDescLabel_->setStyleSheet("color: #8e8e8e; border: none; background: transparent;");
        modeDescLabel_->setWordWrap(true);
        mcLay->addWidget(modeDescLabel_);
        cLay->addWidget(modeCard);

        // Section Header: Providers
        auto* provHeader = new QLabel(QT(L"Провайдеры и параметры шлюзов", L"Providers & Gateway Configurations"));
        provHeader->setFont(QFont("Segoe UI Variable Text", 10, QFont::Bold));
        provHeader->setStyleSheet("color: #8e8e8e; margin-top: 4px; background: transparent;");
        cLay->addWidget(provHeader);

        // 1. zDPI
        auto* bdTestBtn = makeProvBtn(QT(L"Тестер стратегий", L"Strategy Tester"), []() { LaunchBin(L"byedpi_tester.exe"); });
        bdRestartBtn_ = makeMiniBtn("↻", QT(L"Перезапустить", L"Restart", L"Redemarrer"), [this]() {
            controller::ServiceController::Instance().byedpi.Restart();
            updateUiState();
        });
        bdToggleBtn_ = makeMiniBtn("▶", QT(L"Запустить", L"Start", L"Demarrer"), [this]() {
            controller::ServiceController::Instance().ToggleByeDPI();
            updateUiState();
        });
        cLay->addWidget(createProviderCard(
            "zDPI",
            QT(L"Порт 1780", L"Port 1780"),
            QT(L"Локальный обход блокировок DPI (YouTube, Discord и веб-сайты) без нагрузки на сервер.",
               L"Local DPI packet bypass (YouTube, Discord, streaming) without remote server load."),
            { bdTestBtn }, bdRestartBtn_, bdToggleBtn_).card);

        // 2. Tor
        auto* torBridgesBtn = makeProvBtn(QT(L"Редактор мостов", L"Bridges Config"), []() { LaunchBin(L"edit_bridges.exe"); });
        auto* torTgBtn = makeMiniTgBtn(QT(L"Добавить Tor в Telegram (9853)", L"Add Tor to Telegram (9853)"), []() {
            OpenTgLink(L"tg://socks?server=127.0.0.1&port=9853");
        });
        torRestartBtn_ = makeMiniBtn("↻", QT(L"Перезапуск (Ctrl + Клик = Новая цепь)", L"Restart (Ctrl + Click = New Circuit)"), [this]() {
            auto& ctrl = controller::ServiceController::Instance();
            if (QApplication::keyboardModifiers() & Qt::ControlModifier) {
                ctrl.tor.NewCircuit();
            } else {
                ctrl.tor.Restart();
            }
            updateUiState();
        });
        torToggleBtn_ = makeMiniBtn("▶", QT(L"Запустить", L"Start", L"Demarrer"), [this]() {
            controller::ServiceController::Instance().ToggleTor();
            updateUiState();
        });
        cLay->addWidget(createProviderCard(
            "Tor",
            QT(L"Порт 9853 / HTTP 9854", L"Port 9853 / HTTP 9854"),
            QT(L"Анонимная многоузловая луковая сеть. Поддержка мостов obfs4, snowflake, webtunnel.",
               L"Anonymous multi-hop onion routing network with obfs4, snowflake, and webtunnel bridge support."),
            { torBridgesBtn }, torRestartBtn_, torToggleBtn_, torTgBtn).card);

        // 3. Opera Proxy
        auto* operaCfgBtn = makeProvBtn(QT(L"Настройки operaproxy", L"Opera Proxy Settings", L"Paramètres Opera Proxy"), []() {
            LaunchBin(L"opera_settings.exe");
        });
        operaRestartBtn_ = makeMiniBtn("↻", QT(L"Перезапустить", L"Restart", L"Redemarrer"), [this]() {
            controller::ServiceController::Instance().opera.Restart();
            updateUiState();
        });
        operaToggleBtn_ = makeMiniBtn("▶", QT(L"Запустить", L"Start", L"Demarrer"), [this]() {
            controller::ServiceController::Instance().ToggleOpera();
            updateUiState();
        });
        cLay->addWidget(createProviderCard(
            "Opera Proxy",
            QT(L"Порт 1785", L"Port 1785"),
            QT(L"Высокоскоростной туннель через европейские, американские и азиатские серверы Opera.",
               L"High-speed proxy tunnel through European, American, and Asian Opera infrastructure."),
            { operaCfgBtn }, operaRestartBtn_, operaToggleBtn_).card);

        // 4. SVPN / SSH Tunnel
        auto* sshCfgBtn = makeProvBtn(QT(L"Настройки сервера VPS", L"VPS Credentials"), []() { LaunchBin(L"ssh_settings.exe"); });
        int sshPort = sc.config.getInt("ssh_socks_port", 1770);
        auto* sshTgBtn = makeMiniTgBtn(
            QT(L"Добавить SSH (", L"Add SSH (") + QString::number(sshPort) + QT(L") в Telegram", L") to Telegram"),
            []() {
                int p = controller::ServiceController::Instance().config.getInt("ssh_socks_port", 1770);
                OpenTgLink(L"tg://socks?server=127.0.0.1&port=" + std::to_wstring(p));
            });
        sshRestartBtn_ = makeMiniBtn("↻", QT(L"Перезапустить", L"Restart", L"Redemarrer"), [this]() {
            controller::ServiceController::Instance().ssh.Restart();
            updateUiState();
        });
        sshToggleBtn_ = makeMiniBtn("▶", QT(L"Запустить", L"Start", L"Demarrer"), [this]() {
            controller::ServiceController::Instance().ToggleSsh();
            updateUiState();
        });
        cLay->addWidget(createProviderCard(
            QT(L"SVPN / SSH Туннель", L"SVPN / SSH Tunnel"),
            QT(L"Порт ", L"Port ") + QString::number(sshPort),
            QT(L"Высокоскоростной C++ SOCKS5 туннель к вашему личному VPS с безопасным хранением учетных данных.",
               L"High-speed C++ SOCKS5 tunnel to your personal VPS with secure password management."),
            { sshCfgBtn }, sshRestartBtn_, sshToggleBtn_, sshTgBtn).card);

        // 5. VLESS / EVPN (hidden when mode is not evpn)
        auto* vlessCfgBtn = makeProvBtn(QT(L"Настройки VLESS", L"VLESS Settings"), []() { LaunchBin(L"vless_settings.exe"); });
        auto* vlessBlBtn = makeProvBtn(QT(L"Черный список", L"Blacklist", L"Liste noire"), []() { OpenEvpnBlacklist(); });
        vlessRestartBtn_ = makeMiniBtn("↻", QT(L"Перезапустить", L"Restart", L"Redemarrer"), [this]() {
            auto& ctrl = controller::ServiceController::Instance();
            if (ctrl.evpn.IsRunning()) ctrl.evpn.Restart();
            else ctrl.vless.Restart();
            updateUiState();
        });
        vlessToggleBtn_ = makeMiniBtn("▶", QT(L"Запустить", L"Start", L"Demarrer"), [this]() {
            auto& ctrl = controller::ServiceController::Instance();
            if (ctrl.GetModeType() == "evpn") {
                if (ctrl.evpn.IsRunning()) ctrl.evpn.Stop();
                else ctrl.evpn.Start();
            } else {
                ctrl.ToggleVless();
            }
            updateUiState();
        });
        vlessCard_ = createProviderCard(
            "VLESS / EVPN",
            QT(L"Порт 1790", L"Port 1790"),
            QT(L"Ядро Sing-box: VLESS Reality, ShadowTLS, Trojan и динамическая ротация серверов.",
               L"Sing-box core with VLESS Reality, ShadowTLS, Trojan, and subscription server rotation."),
            { vlessCfgBtn, vlessBlBtn }, vlessRestartBtn_, vlessToggleBtn_);
        cLay->addWidget(vlessCard_.card);

        // 6. Telegram WebSocket Proxy (TGWS)
        auto* tgwsTgBtn = makeMiniTgBtn(QT(L"Добавить TGWS в Telegram (MTProto)", L"Add TGWS to Telegram (MTProto)"), []() {
            auto& cfg = controller::ServiceController::Instance().config;
            int port = cfg.getInt("tgws_port", 1480);
            std::string sec = cfg.getString("tgws_secret", std::string(32, '0'));
            std::wstring uri = L"tg://proxy?server=127.0.0.1&port=" + std::to_wstring(port) + L"&secret=" + utils::Utf8ToUtf16(sec);
            OpenTgLink(uri);
        });
        auto* tgwsCfgBtn = makeProvBtn(QT(L"Настройки TGWS", L"TGWS Settings", L"Paramètres TGWS"), []() { LaunchBin(L"tgws_settings.exe"); });
        tgwsRestartBtn_ = makeMiniBtn("↻", QT(L"Перезапустить", L"Restart", L"Redemarrer"), [this]() {
            controller::ServiceController::Instance().tgws.Restart();
            updateUiState();
        });
        tgwsToggleBtn_ = makeMiniBtn("▶", QT(L"Запустить", L"Start", L"Demarrer"), [this]() {
            controller::ServiceController::Instance().ToggleTgws();
            updateUiState();
        });
        cLay->addWidget(createProviderCard(
            "Telegram WS Proxy (TGWS)",
            QT(L"Порт 1480", L"Port 1480"),
            QT(L"Мультиплексированный SOCKS5 и MTProto прокси с маскировкой Fake TLS для Telegram.",
               L"Multiplexed SOCKS5 and MTProto proxy with Fake TLS obfuscation for Telegram Desktop."),
            { tgwsCfgBtn }, tgwsRestartBtn_, tgwsToggleBtn_, tgwsTgBtn).card);

        // 7. Gatik Router
        auto* gatikTgBtn = makeMiniTgBtn(QT(L"Добавить Gatik в Telegram (1777)", L"Add Gatik to Telegram (1777)"), []() {
            OpenTgLink(L"tg://socks?server=127.0.0.1&port=1777");
        });
        gatikRestartBtn_ = makeMiniBtn("↻", QT(L"Перезапуск Gatik", L"Restart Gatik"), [this]() {
            controller::ServiceController::Instance().tgws.RestartGatik();
            updateUiState();
        });
        gatikToggleBtn_ = makeMiniBtn("▶", QT(L"Запустить / Остановить Gatik", L"Start / Stop Gatik"), [this]() {
            auto& tg = controller::ServiceController::Instance().tgws;
            if (tg.IsGatikRunning()) tg.StopGatik();
            else tg.StartGatik();
            updateUiState();
        });
        cLay->addWidget(createProviderCard(
            QT(L"Умный шлюз Gatik", L"Smart Gateway Gatik"),
            QT(L"Порт 1777", L"Port 1777"),
            QT(L"Нативный C++ балансировщик и акселератор для Telegram, оптимизирующий сетевые маршруты.",
               L"Native C++ smart router and balancer for accelerating Telegram connections."),
            {}, gatikRestartBtn_, gatikToggleBtn_, gatikTgBtn).card);

        // Section: Split Tunneling & System Interception
        auto* scHeader = new QLabel(QT(L"Системный перехват и проксификация", L"System Redirection & Proxification"));
        scHeader->setFont(QFont("Segoe UI Variable Text", 10, QFont::Bold));
        scHeader->setStyleSheet("color: #8e8e8e; margin-top: 6px; background: transparent;");
        cLay->addWidget(scHeader);

        interceptorProxiBtn_ = makeProvBtn(
            QT(L"Путь к проксификатору", L"Path to Proxifier", L"Chemin vers Proxifier"),
            []() { LaunchBin(L"programs_settings.exe"); });
        interceptorTunBtn_ = makeProvBtn(
            QT(L"Параметры TUN (Sing-box) →", L"Sing-box TUN Config →", L"Paramètres TUN (Sing-box) →"),
            []() { LaunchBin(L"rules_editor.exe"); });
        interceptorRulesBtn_ = makeProvBtn(
            QT(L"Редактор правил (Toinet.ppx) →", L"Rules Editor (Toinet.ppx) →", L"Éditeur de règles (Toinet.ppx) →"),
            []() { LaunchBin(L"rules_editor.exe"); });

        proxRestartBtn_ = makeMiniBtn("↻", QT(L"Перезапустить", L"Restart"), [this]() {
            auto& ctrl = controller::ServiceController::Instance();
            std::string m = ctrl.GetModeType();
            if (m == "tun") ctrl.modeMgr.RestartSingboxTun(ctrl.config);
            else if (m == "empty") ctrl.modeMgr.RestartProxifier();
            else if (m == "inetcpl") ctrl.modeMgr.RestartInetcplProxy(ctrl.config);
            else if (m == "evpn") ctrl.evpn.Restart();
            ctrl.UpdateStatus();
            updateUiState();
        });
        proxToggleBtn_ = makeMiniBtn("▶", QT(L"Запустить", L"Start"), [this]() {
            auto& ctrl = controller::ServiceController::Instance();
            std::string m = ctrl.GetModeType();
            if (m == "tun") ctrl.ToggleTun();
            else if (m == "empty") ctrl.ToggleProxifier();
            else if (m == "inetcpl") ctrl.ToggleInetcplRules();
            else if (m == "evpn") {
                if (ctrl.evpn.IsRunning()) ctrl.evpn.Stop();
                else ctrl.evpn.Start();
                ctrl.UpdateStatus();
            }
            updateUiState();
        });

        interceptorCard_ = createProviderCard(
            QT(L"Системный перехват и проксификатор", L"System Redirection & Proxifier", L"Redirection système et Proxifier"),
            "",
            QT(L"Маршрутизация приложений и хостов через Toinet.ppx с гибкой фильтрацией.",
               L"Application and hostname routing via Toinet.ppx with flexible filtering rules."),
            { interceptorProxiBtn_, interceptorTunBtn_, interceptorRulesBtn_ },
            proxRestartBtn_, proxToggleBtn_);
        cLay->addWidget(interceptorCard_.card);

        cLay->addStretch();
        scroll->setWidget(content);
        lay->addWidget(scroll);
    }

    void buildSettingsView() {
        auto& sc = controller::ServiceController::Instance();
        auto* lay = new QVBoxLayout(settingsView_);
        lay->setContentsMargins(20, 16, 20, 16);
        lay->setSpacing(10);

        auto* header = new QHBoxLayout();
        auto* backBtn = makeBackButton([this]() {
            stacked_->setCurrentWidget(connectView_);
            updateUiState();
        });
        auto* headerTitle = new QLabel(QT(L"Настройки", L"Settings"));
        headerTitle->setFont(QFont("Segoe UI Variable Text", 15, QFont::Bold));
        headerTitle->setStyleSheet("color: #FFFFFF; background: transparent;");
        header->addWidget(backBtn);
        header->addWidget(headerTitle);
        header->addStretch();
        lay->addLayout(header);

        auto* scroll = new QScrollArea();
        scroll->setWidgetResizable(true);
        scroll->setStyleSheet("border: none; background-color: #202020;");
        scroll->viewport()->setStyleSheet("background-color: #202020; border: none;");

        auto* content = new QWidget();
        content->setStyleSheet("background-color: #202020;");
        auto* cLay = new QVBoxLayout(content);
        cLay->setContentsMargins(2, 2, 8, 2);
        cLay->setSpacing(10);

        auto addSec = [&](const QString& text, int topMargin = 8) {
            auto* lbl = new QLabel(text);
            lbl->setFont(QFont("Segoe UI Variable Text", 10, QFont::Bold));
            lbl->setStyleSheet(QString("color: #9d9d9d; margin-top: %1px; background: transparent;").arg(topMargin));
            cLay->addWidget(lbl);
        };

        // Group 1: Diagnostics & Logs
        addSec(QT(L"Журнал и диагностика", L"Logs & Diagnostics"), 4);
        auto* logBtn = makeActionBtn(QT(L"Показать логи", L"Show Logs"), []() { LaunchBin(L"app_log_window.exe"); });
        cLay->addWidget(new CardRow(
            QT(L"Журнал событий приложения", L"Application Logs"),
            QT(L"Консольный вывод, отладка процессов и статус сетевых служб.",
               L"Process console output, debugging, and service status events."),
            logBtn));

        // Group 2: Autostart
        addSec(QT(L"Параметры автозапуска", L"Autostart Options"));
        auto* astBtn = makeActionBtn(QT(L"Настроить службы", L"Configure Services"), []() { LaunchBin(L"autostart_settings.exe"); });
        cLay->addWidget(new CardRow(
            QT(L"Выбор служб для автозапуска", L"Autostart Services Selection"),
            QT(L"Выбор конкретных модулей (zDPI, Tor, SSH, Opera, Proxifier) при старте.",
               L"Select individual services (zDPI, Tor, SSH, Opera, Proxifier) to boot on program startup."),
            astBtn));

        // Group 3: Pip (PyPI) Proxying
        addSec(QT(L"Проксирование pip (PyPI)", L"pip (PyPI) Proxying", L"Proxy pip (PyPI)"));
        pipCombo_ = new QComboBox();
        pipCombo_->setFixedWidth(160);
        pipCombo_->setFixedHeight(28);
        pipCombo_->setCursor(Qt::PointingHandCursor);
        pipCombo_->setStyleSheet(R"(
            QComboBox {
                background-color: #2b2b2b;
                color: #FFFFFF;
                border: 1px solid #3c3c3c;
                border-radius: 5px;
                padding: 2px 8px;
                font-size: 11px;
                font-weight: 500;
            }
            QComboBox:hover { border-color: #0078D4; }
            QComboBox QAbstractItemView {
                background-color: #2b2b2b;
                color: #ffffff;
                selection-background-color: #005FB8;
            }
        )");

        auto pipOpts = GetPipOptions(sc.config);
        pipCombo_->blockSignals(true);
        for (const auto& o : pipOpts) {
            pipCombo_->addItem(o.label, QString(o.val));
        }
        std::string curPip = GetCurrentPipProvider(sc.config);
        for (int i = 0; i < (int)pipOpts.size(); ++i) {
            if (curPip == pipOpts[i].val) {
                pipCombo_->setCurrentIndex(i);
                break;
            }
        }
        pipCombo_->blockSignals(false);
        connect(pipCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
            if (!pipCombo_) return;
            QString prov = pipCombo_->itemData(idx).toString();
            ApplyPipProvider(prov.toStdString());
            RebuildTrayMenu();
        });
        cLay->addWidget(new CardRow(
            QT(L"Провайдер проксирования pip", L"pip Proxy Provider", L"Fournisseur de proxy pip"),
            QT(L"Ускоряет и разблокирует загрузку и установку Python-пакетов через PyPI.",
               L"Accelerate and unblock Python package installations from PyPI.",
               L"Accélérer et débloquer les téléchargements de paquets Python depuis PyPI."),
            pipCombo_));

        // Group 4: System DNS
        addSec(QT(L"Системный DNS (требуются права администратора)", L"System DNS (Admin rights required)"));
        auto* dnsWidget = new QWidget();
        auto* dwLay = new QHBoxLayout(dnsWidget);
        dwLay->setContentsMargins(0, 0, 0, 0);
        dwLay->setSpacing(6);
        dwLay->addWidget(makeActionBtn("Comms DNS", []() { controller::ServiceController::Instance().SetDns("comms"); }, true));
        dwLay->addWidget(makeActionBtn(QT(L"Сброс", L"Reset"), []() { controller::ServiceController::Instance().SetDns("reset"); }));
        cLay->addWidget(new CardRow(
            "Comms DNS (83.220.169.155 / 212.109.195.93)",
            QT(L"Надежный DNS без блокировок (Comms DNS) или сброс к DNS провайдера по умолчанию.",
               L"Uncensored low-latency DNS (Comms DNS) or reset to network default."),
            dnsWidget));

        // Group 5: Background Tools & Utilities
        addSec(QT(L"Утилиты и обслуживание системы", L"System Maintenance & Utilities"));
        auto* utilsWidget = new QWidget();
        auto* uwLay = new QHBoxLayout(utilsWidget);
        uwLay->setContentsMargins(0, 0, 0, 0);
        uwLay->setSpacing(6);
        // uwLay->addWidget(makeActionBtn(QT(L"Очистить кэш", L"Clear Cache"), []() { utils::CleanDataDirectory(); }));
        uwLay->addWidget(makeActionBtn(QT(L"Папка проекта", L"Open Folder"), []() { utils::OpenProjectFolder(); }));
        uwLay->addWidget(makeActionBtn(QT(L"Параметры прокси", L"Proxy Settings"), []() { utils::OpenBrowserProperties(); }));
        cLay->addWidget(new CardRow(
            QT(L"Служебные утилиты", L"Service Utilities"),
            QT(L"Открытие папки программы и встроенных параметров прокси-сервера Windows.",
               L"Open project directory and built-in Windows proxy settings."),
            utilsWidget));

        auto* shortcutBtn = makeActionBtn(QT(L"Создать ярлык", L"Create Shortcut"), []() { utils::CreateDesktopShortcut(); });
        cLay->addWidget(new CardRow(
            QT(L"Ярлык на рабочем столе", L"Desktop Shortcut"),
            QT(L"Создать удобный ярлык быстрого запуска программы на рабочем столе Windows.",
               L"Create a quick launch desktop shortcut for easy access."),
            shortcutBtn));

        auto* extBtn = makeActionBtn(QT(L"Запуск/Стоп", L"Start/Stop"), [this]() {
            auto& ctrl = controller::ServiceController::Instance();
            if (ctrl.ext.IsRunning()) ctrl.ext.StopAll();
            else ctrl.ext.StartAll();
            updateUiState();
        });
        cLay->addWidget(new CardRow(
            QT(L"Дополнительные фоновые программы (Ext)", L"External Background Programs"),
            QT(L"Запуск сторонних утилит и проксификаторов, прописанных в конфигурации.",
               L"Launch custom background programs specified in configuration."),
            extBtn));

        // Group 6: Application & Network Interface Settings
        addSec(QT(L"Параметры интерфейса и сети", L"Interface & Network Settings"));

        const char* comboStyle = R"(
            QComboBox {
                background-color: #2d2d2d;
                color: #FFFFFF;
                border: 1px solid #3c3c3c;
                border-radius: 6px;
                padding: 4px 10px;
                font-size: 11px;
                font-weight: bold;
            }
            QComboBox:hover { background-color: #383838; border-color: #484848; }
            QComboBox::drop-down { border: none; width: 16px; }
            QComboBox QAbstractItemView {
                background-color: #2b2b2b;
                color: #FFFFFF;
                border: 1px solid #383838;
                selection-background-color: #005FB8;
                selection-color: #FFFFFF;
                outline: none;
            }
        )";

        auto* toTrayBtn = makeActionBtn(QT(L"В трей", L"To Tray", L"En barre"), [this]() {
            auto& ctrl = controller::ServiceController::Instance();
            ctrl.config["ui_type"] = "tray";
            config::SaveConfig(ctrl.config);
            RebuildTrayMenu();
            hide();
            if (g_tray) {
                g_tray->showMessage(
                    "ToInet",
                    QT(L"Программа переведена в режим трея", L"Program switched to system tray mode", L"Programme réduit dans la barre"),
                    QSystemTrayIcon::Information,
                    2500);
            }
        });
        cLay->addWidget(new CardRow(
            QT(L"Режим трея", L"Tray Mode"),
            QT(L"Свернуть программу в системный трей (фоновый режим работы).",
               L"Minimize application window to system tray background mode."),
            toTrayBtn));

        inetcplPortSpin_ = new QSpinBox();
        inetcplPortSpin_->setRange(1024, 65535);
        inetcplPortSpin_->setValue(sc.config.getInt("inetcpl_socks_port", 2080));
        inetcplPortSpin_->setCursor(Qt::PointingHandCursor);
        inetcplPortSpin_->setStyleSheet(R"(
            QSpinBox {
                background-color: #2d2d2d;
                color: #FFFFFF;
                border: 1px solid #3c3c3c;
                border-radius: 6px;
                padding: 4px 10px;
                font-size: 11px;
                font-weight: bold;
            }
            QSpinBox:hover { background-color: #383838; border-color: #484848; }
        )");
        connect(inetcplPortSpin_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int val) {
            auto& ctrl = controller::ServiceController::Instance();
            ctrl.config["inetcpl_socks_port"] = val;
            config::SaveConfig(ctrl.config);
            if (ctrl.GetModeType() == "inetcpl" && ctrl.IsProxyEnabled()) {
                ctrl.modeMgr.RestartInetcplProxy(ctrl.config);
            }
            updateUiState();
        });
        cLay->addWidget(new CardRow(
            QT(L"Порт SOCKS выхода inetcpl", L"inetcpl SOCKS Output Port"),
            QT(L"Локальный порт системного прокси Windows (inetcpl.cpl) с маршрутизацией по правилам (по умолчанию: 2080).",
               L"Local Windows system proxy port (inetcpl.cpl) with rule-based routing (default: 2080)."),
            inetcplPortSpin_));

        auto* langCombo = new QComboBox();
        struct LangOpt { const char* code; QString label; };
        std::vector<LangOpt> langs = {
            { "auto", QT(L"Авто (Система)", L"Auto (System)", L"Auto (Système)") },
            { "ru", "Русский" },
            { "en", "English" },
            { "fr", "Français" }
        };
        for (const auto& l : langs) langCombo->addItem(l.label, QString(l.code));
        std::string curLang = sc.config.getString("language", "auto");
        langCombo->blockSignals(true);
        for (int i = 0; i < (int)langs.size(); ++i) {
            if (curLang == langs[i].code) {
                langCombo->setCurrentIndex(i);
                break;
            }
        }
        langCombo->blockSignals(false);
        langCombo->setStyleSheet(comboStyle);
        langCombo->setCursor(Qt::PointingHandCursor);
        connect(langCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, langCombo](int idx) {
            std::string code = langCombo->itemData(idx).toString().toStdString();
            auto& ctrl = controller::ServiceController::Instance();
            ctrl.config["language"] = code;
            config::SaveConfig(ctrl.config);
            utils::SetLanguage(code);
            RebuildTrayMenu();
            retranslateUi();
        });
        cLay->addWidget(new CardRow(
            QT(L"Язык программы", L"Application Language", L"Langue de l'application"),
            QT(L"Выбор языка интерфейса окна и контекстного меню.",
               L"Select display language for window and tray menus.",
               L"Sélectionnez la langue d'affichage des fenêtres et des menus contextuels."),
            langCombo));

        // Group 7: Exit & Restart
        addSec(QT(L"Системные команды", L"System Actions"));
        auto* reBtn = makeActionBtn(QT(L"Перезапуск", L"Restart"), []() {
            controller::ServiceController::Instance().RestartApp();
        });
        cLay->addWidget(new CardRow(
            QT(L"Перезапуск ToInet", L"Restart ToInet"),
            QT(L"Перезапустить приложение и завершить все дочерние процессы.",
               L"Restart the application and re-initialize background services."),
            reBtn));

        auto* exitBtn = makeActionBtn(QT(L"Выход", L"Exit"), []() {
            controller::ServiceController::Instance().ExitApp();
            if (g_app) g_app->quit();
        }, false, true);
        cLay->addWidget(new CardRow(
            QT(L"Выход из программы", L"Exit Application"),
            QT(L"Полностью закрыть ToInet и восстановить сетевые параметры.",
               L"Completely terminate ToInet and restore network settings."),
            exitBtn));

        cLay->addStretch();
        scroll->setWidget(content);
        lay->addWidget(scroll);
    }

    void buildEasyView() {
        auto* lay = new QVBoxLayout(easyView_);
        lay->setContentsMargins(28, 24, 28, 24);
        lay->setSpacing(12);

        auto* title = new QLabel("ToInet");
        title->setFont(QFont("Segoe UI Variable Text", 22, QFont::Bold));
        title->setAlignment(Qt::AlignCenter);
        title->setStyleSheet("color: #FFFFFF; background: transparent;");
        lay->addWidget(title);

        auto* sub = new QLabel("Простой режим • sing-box + inetcpl • Comms DNS");
        sub->setFont(QFont("Segoe UI Variable Text", 9));
        sub->setAlignment(Qt::AlignCenter);
        sub->setStyleSheet("color: #8e8e8e; background: transparent;");
        lay->addWidget(sub);

        easyStatusChip_ = new QLabel("Отключено");
        easyStatusChip_->setFont(QFont("Segoe UI Variable Text", 9, QFont::Bold));
        easyStatusChip_->setAlignment(Qt::AlignCenter);
        easyStatusChip_->setWordWrap(true);
        easyStatusChip_->setStyleSheet(R"(
            QLabel {
                background-color: #2b2b2b;
                color: #9d9d9d;
                border: 1px solid #383838;
                border-radius: 12px;
                padding: 6px 14px;
            }
        )");
        lay->addWidget(easyStatusChip_);

        lay->addStretch(1);

        auto* btnRow = new QHBoxLayout();
        btnRow->setAlignment(Qt::AlignCenter);
        easyPowerBtn_ = new PowerButton();
        connect(easyPowerBtn_, &QPushButton::clicked, this, [this]() {
            controller::ServiceController::Instance().ToggleAll();
            updateEasyUiState();
        });
        btnRow->addWidget(easyPowerBtn_);
        lay->addLayout(btnRow);

        lay->addStretch(1);

        easyZdpiLabel_ = new QLabel("zDPI: ожидание запуска");
        easyZdpiLabel_->setFont(QFont("Segoe UI Variable Text", 9));
        easyZdpiLabel_->setAlignment(Qt::AlignCenter);
        easyZdpiLabel_->setStyleSheet("color: #9d9d9d; background: transparent;");
        lay->addWidget(easyZdpiLabel_);

        const char* btnStyle = R"(
            QPushButton {
                background-color: #2b2b2b;
                color: #FFFFFF;
                border: 1px solid #3c3c3c;
                border-radius: 8px;
                padding: 10px 14px;
                font-size: 13px;
                font-weight: bold;
            }
            QPushButton:hover { background-color: #363636; border-color: #505050; }
            QPushButton:pressed { background-color: #222222; }
        )";

        auto* tgBtn = new QPushButton("Добавить Tor в Telegram");
        tgBtn->setCursor(Qt::PointingHandCursor);
        tgBtn->setStyleSheet(btnStyle);
        connect(tgBtn, &QPushButton::clicked, this, []() {
            OpenTgLink(L"tg://socks?server=127.0.0.1&port=9853");
        });
        lay->addWidget(tgBtn);

        auto* shortcutBtn = new QPushButton("Создать ярлык на рабочем столе");
        shortcutBtn->setCursor(Qt::PointingHandCursor);
        shortcutBtn->setStyleSheet(btnStyle);
        connect(shortcutBtn, &QPushButton::clicked, this, [shortcutBtn]() {
            if (utils::CreateEasyDesktopShortcut()) {
                shortcutBtn->setText("Ярлык создан на рабочем столе!");
            } else {
                shortcutBtn->setText("Не удалось создать ярлык");
            }
        });
        lay->addWidget(shortcutBtn);
    }

    QStackedWidget* stacked_ = nullptr;
    QWidget* connectView_ = nullptr;
    QWidget* providerView_ = nullptr;
    QWidget* settingsView_ = nullptr;
    QWidget* easyView_ = nullptr;

    PowerButton* powerBtn_ = nullptr;
    QLabel* statusChip_ = nullptr;
    QLabel* statusDesc_ = nullptr;
    QLabel* errorLabel_ = nullptr;
    Win11LinearProgress* progressBar_ = nullptr;
    QPushButton* btnProvider_ = nullptr;
    QPushButton* btnSettings_ = nullptr;
    QPushButton* torSwitchBtn_ = nullptr;
    QPushButton* evpnSwitchBtn_ = nullptr;
    QPushButton* evpnBanBtn_ = nullptr;

    std::map<std::string, QPushButton*> modeChips_;
    QLabel* modeDescLabel_ = nullptr;

    QPushButton *bdRestartBtn_ = nullptr, *bdToggleBtn_ = nullptr;
    QPushButton *torRestartBtn_ = nullptr, *torToggleBtn_ = nullptr;
    QPushButton *operaRestartBtn_ = nullptr, *operaToggleBtn_ = nullptr;
    QPushButton *sshRestartBtn_ = nullptr, *sshToggleBtn_ = nullptr;
    QPushButton *vlessRestartBtn_ = nullptr, *vlessToggleBtn_ = nullptr;
    QPushButton *tgwsRestartBtn_ = nullptr, *tgwsToggleBtn_ = nullptr;
    QPushButton *gatikRestartBtn_ = nullptr, *gatikToggleBtn_ = nullptr;
    QPushButton *proxRestartBtn_ = nullptr, *proxToggleBtn_ = nullptr;

    QPushButton *interceptorProxiBtn_ = nullptr, *interceptorTunBtn_ = nullptr, *interceptorRulesBtn_ = nullptr;
    ProviderCardRefs vlessCard_;
    ProviderCardRefs interceptorCard_;

    QSpinBox* inetcplPortSpin_ = nullptr;
    QComboBox* pipCombo_ = nullptr;

    // Easy view widgets
    PowerButton* easyPowerBtn_ = nullptr;
    QLabel* easyStatusChip_ = nullptr;
    QLabel* easyZdpiLabel_ = nullptr;

    QString lastStatusText_;
    std::string lastStatusMode_;
    std::string lastStyledMode_;
};

class MenuServiceWidget : public QWidget {
public:
    MenuServiceWidget(QMenu* menu, std::function<void()> toggleFn)
        : menu_(menu), toggleFn_(std::move(toggleFn)) {}
protected:
    void mouseReleaseEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            if (!qobject_cast<QPushButton*>(childAt(e->pos()))) {
                menu_->hide();
                toggleFn_();
                RebuildTrayMenu();
            }
        }
        QWidget::mouseReleaseEvent(e);
    }
private:
    QMenu* menu_;
    std::function<void()> toggleFn_;
};

static QWidgetAction* CreateServiceAction(QMenu* menu, const QString& name, bool isRunning,
                                          std::function<void()> toggleFn, std::function<void()> restartFn,
                                          bool isTor = false) {
    auto* wa = new QWidgetAction(menu);
    auto* w = new MenuServiceWidget(menu, toggleFn);
    w->setStyleSheet(R"(
        QWidget { background: transparent; }
        QWidget:hover { background: rgba(255, 255, 255, 0.05); }
        QLabel { padding-left: 5px; font-size: 14px; color: white; }
        QPushButton { background: transparent; border: none; font-size: 16px; font-weight: bold; color: white; }
        QPushButton:hover { background: rgba(255, 255, 255, 0.1); border-radius: 3px; }
    )");
    auto* l = new QHBoxLayout(w);
    l->setContentsMargins(5, 2, 5, 2);
    l->setSpacing(5);
    l->addWidget(new QLabel(name));
    l->addStretch();

    if (isRunning && restartFn) {
        auto* btnRst = new QPushButton("↻");
        btnRst->setFixedSize(24, 24);
        btnRst->setCursor(Qt::PointingHandCursor);
        btnRst->setToolTip(isTor ? QT(L"Перезапуск (Ctrl + Клик = Новая цепь)", L"Restart (Ctrl + Click = New Circuit)")
                                 : QT(L"Перезапустить", L"Restart"));
        QObject::connect(btnRst, &QPushButton::clicked, [menu, restartFn, isTor]() {
            menu->hide();
            if (isTor && (QApplication::keyboardModifiers() & Qt::ControlModifier)) {
                controller::ServiceController::Instance().tor.NewCircuit();
            } else {
                restartFn();
            }
            RebuildTrayMenu();
        });
        l->addWidget(btnRst);
    }

    auto* btnPlay = new QPushButton(isRunning ? "■" : "▶");
    btnPlay->setFixedSize(24, 24);
    btnPlay->setCursor(Qt::PointingHandCursor);
    btnPlay->setToolTip(isRunning ? QT(L"Остановить", L"Stop") : QT(L"Запустить", L"Start"));
    btnPlay->setStyleSheet(isRunning
        ? "QPushButton { color: #ff5555; } QPushButton:hover { background: rgba(255, 255, 255, 0.1); }"
        : "QPushButton { color: #55ff55; } QPushButton:hover { background: rgba(255, 255, 255, 0.1); }");
    QObject::connect(btnPlay, &QPushButton::clicked, [menu, toggleFn]() {
        menu->hide();
        toggleFn();
        RebuildTrayMenu();
    });
    l->addWidget(btnPlay);

    wa->setDefaultWidget(w);
    return wa;
}

static void RebuildTrayMenu() {
    if (!g_trayMenu) return;
    g_trayMenu->clear();

    auto& sc = controller::ServiceController::Instance();
    sc.UpdateStatus();

    if (g_simpleMode) {
        g_trayMenu->addAction(sc.IsProxyEnabled() ? QT(L"Остановить всё", L"Stop All")
                                                  : QT(L"Запуск", L"Start"),
                              []() { controller::ServiceController::Instance().ToggleAll(); RebuildTrayMenu(); });

        std::string m = sc.GetModeType();
        if (m == "inetcpl") {
            bool act = sc.modeMgr.IsInetcplActive();
            g_trayMenu->addAction(act ? QT(L"Отключить inetcpl (по правилам)", L"Disconnect inetcpl (by rules)")
                                      : QT(L"Подключить inetcpl (по правилам)", L"Connect inetcpl (by rules)"),
                                  []() { controller::ServiceController::Instance().ToggleInetcplRules(); RebuildTrayMenu(); });
        } else if (m == "tun") {
            bool act = sc.modeMgr.IsTunRunning();
            g_trayMenu->addAction(act ? QT(L"Отключить TUN (по правилам)", L"Disconnect TUN (by rules)")
                                      : QT(L"Подключить TUN (по правилам)", L"Connect TUN (by rules)"),
                                  []() { controller::ServiceController::Instance().ToggleTun(); RebuildTrayMenu(); });
            g_trayMenu->addAction(QT(L"Продвинутые настройки TUN", L"Advanced TUN Settings"),
                                  []() { LaunchBin(L"rules_editor.exe"); });
        } else if (m == "evpn") {
            g_trayMenu->addAction(QT(L"Сменить сервер", L"Change server"),
                                  []() { controller::ServiceController::Instance().evpn.NextServer(); });
        } else if (m == "empty") {
            bool act = sc.modeMgr.IsProxifierRunning();
            g_trayMenu->addAction(act ? QT(L"Отключить Проксификатор", L"Disconnect Proxifier")
                                      : QT(L"Подключить Проксификатор", L"Connect Proxifier"),
                                  []() { controller::ServiceController::Instance().ToggleProxifier(); RebuildTrayMenu(); });
        }

        g_trayMenu->addSeparator();
        auto* modeM = g_trayMenu->addMenu(QT(L"Режим", L"Mode", L"Mode"));
        for (const char* mv : { "empty", "inetcpl", "tun", "evpn" }) {
            QString label = QString(mv).at(0).toUpper() + QString(mv).mid(1);
            if (QString(mv) == "tun" || QString(mv) == "evpn") label += " режим";
            auto* a = modeM->addAction(label);
            a->setCheckable(true);
            a->setChecked(m == mv);
            std::string ms(mv);
            QObject::connect(a, &QAction::triggered, [ms]() {
                controller::ServiceController::Instance().SetModeType(ms);
                RebuildTrayMenu();
            });
        }

        g_trayMenu->addSeparator();
        g_trayMenu->addAction(QT(L"Настройки", L"Settings"), []() { g_simpleMode = false; RebuildTrayMenu(); });
        g_trayMenu->addAction(QT(L"Перезапуск", L"Restart", L"Redémarrer"), []() { controller::ServiceController::Instance().RestartApp(); });
        g_trayMenu->addAction(QT(L"Выход", L"Exit", L"Quitter"), []() { controller::ServiceController::Instance().ExitApp(); g_app->quit(); });
        return;
    }

    // Advanced Mode
    bool isEn = (utils::GetLanguage() == utils::Lang::EN);
    bool ruFeatures = !isEn || sc.config.getBool("enable_ru_features", false);

    auto* ctrlMenu = g_trayMenu->addMenu(QT(L"Управление компонентами", L"Service Control", L"Contrôle des services"));
    ctrlMenu->addAction(CreateServiceAction(ctrlMenu, "TOR", sc.tor.IsRunning(),
        [&]() { sc.ToggleTor(); }, [&]() { sc.tor.Restart(); }, true));
    ctrlMenu->addAction(CreateServiceAction(ctrlMenu, "zDPI", sc.byedpi.IsRunning(),
        [&]() { sc.ToggleByeDPI(); }, [&]() { sc.byedpi.Restart(); }));
    ctrlMenu->addAction(CreateServiceAction(ctrlMenu, "Opera Proxy", sc.opera.IsRunning(),
        [&]() { sc.ToggleOpera(); }, [&]() { sc.opera.Restart(); }));
    ctrlMenu->addAction(CreateServiceAction(ctrlMenu, "SSH Tunnel", sc.ssh.IsRunning(),
        [&]() { sc.ToggleSsh(); }, [&]() { sc.ssh.Restart(); }));
    if (ruFeatures) {
        ctrlMenu->addAction(CreateServiceAction(ctrlMenu, "TGWS", sc.tgws.IsRunning(),
            [&]() { sc.ToggleTgws(); }, [&]() { sc.tgws.Restart(); }));
    }
    if (sc.GetModeType() == "tun") {
        ctrlMenu->addAction(CreateServiceAction(ctrlMenu, "Sing-box TUN", sc.modeMgr.IsTunRunning(),
            [&]() { sc.ToggleTun(); }, [&]() { sc.modeMgr.RestartSingboxTun(sc.config); }));
    } else if (sc.GetModeType() == "empty") {
        ctrlMenu->addAction(CreateServiceAction(ctrlMenu, QT(L"Проксификатор", L"Proxifier"), sc.modeMgr.IsProxifierRunning(),
            [&]() { sc.ToggleProxifier(); }, [&]() { sc.modeMgr.RestartProxifier(); }));
    }
    ctrlMenu->addAction(CreateServiceAction(ctrlMenu, QT(L"Доп. Программы", L"Ext. Programs"), sc.ext.IsRunning(),
        [&]() { sc.ext.IsRunning() ? sc.ext.StopAll() : sc.ext.StartAll(); },
        [&]() { sc.ext.RestartAll(); }));

    auto* setMenu = g_trayMenu->addMenu(QT(L"Настройки компонентов", L"Component Settings", L"Paramètres des composants"));
    setMenu->addAction(QT(L"Настройки TOR", L"TOR Settings", L"Paramètres TOR"), []() { LaunchBin(L"edit_bridges.exe"); });
    setMenu->addAction(QT(L"Настройки zDPI", L"zDPI Settings", L"Paramètres zDPI"), []() { LaunchBin(L"byedpi_tester.exe"); });
    setMenu->addAction(QT(L"Настройки SSH Туннеля", L"SSH Tunnel Settings", L"Paramètres du tunnel SSH"), []() { LaunchBin(L"ssh_settings.exe"); });
    if (ruFeatures) {
        setMenu->addAction(QT(L"Настройки TGWS Proxy", L"TGWS Proxy Settings"), []() { LaunchBin(L"tgws_settings.exe"); });
    }
    setMenu->addAction(QT(L"Настройки TUN", L"TUN Settings", L"Paramètres TUN"), []() { LaunchBin(L"rules_editor.exe"); });
    setMenu->addAction(QT(L"Пути программ", L"Program Paths", L"Chemins des programmes"), []() { LaunchBin(L"programs_settings.exe"); });

    auto* pipMenu = g_trayMenu->addMenu(QT(L"Проксирование pip (PyPI)", L"pip (PyPI) Proxying", L"Proxy pip (PyPI)"));
    std::string curPip = GetCurrentPipProvider(sc.config);
    for (const auto& opt : GetPipOptions(sc.config)) {
        auto* pAct = pipMenu->addAction(opt.label);
        pAct->setCheckable(true);
        pAct->setChecked(curPip == opt.val);
        std::string valStr(opt.val);
        QObject::connect(pAct, &QAction::triggered, [valStr]() {
            ApplyPipProvider(valStr);
            if (g_win) g_win->updateUiState();
            RebuildTrayMenu();
        });
    }

    auto* tgMenu = g_trayMenu->addMenu(QT(L"Добавить в Telegram", L"Telegram Integration", L"Intégration Telegram"));
    if (ruFeatures) {
        tgMenu->addAction(QT(L"Добавить TGWS MTProto (1480) в Telegram", L"Add TGWS MTProto (1480) to Telegram"), [&]() {
            int p = sc.config.getInt("tgws_port", 1480);
            std::string sec = sc.config.getString("tgws_secret", std::string(32, '0'));
            OpenTgLink(L"tg://proxy?server=127.0.0.1&port=" + std::to_wstring(p) + L"&secret=" + utils::Utf8ToUtf16(sec));
        });
        tgMenu->addAction(QT(L"Добавить Шлюз Gatik (1777) в Telegram", L"Add Smart Router (1777) to Telegram"), []() {
            OpenTgLink(L"tg://socks?server=127.0.0.1&port=1777");
        });
    }
    tgMenu->addAction(QT(L"Добавить TOR (9853) в Telegram", L"Add TOR (9853) to Telegram"), []() {
        OpenTgLink(L"tg://socks?server=127.0.0.1&port=9853");
    });
    int sshP = sc.config.getInt("ssh_socks_port", 1770);
    tgMenu->addAction(QT(L"Добавить SSH (", L"Add SSH (") + QString::number(sshP) + QT(L") в Telegram", L") to Telegram"), [sshP]() {
        OpenTgLink(L"tg://socks?server=127.0.0.1&port=" + std::to_wstring(sshP));
    });

    auto* sysMenu = g_trayMenu->addMenu(QT(L"Системные опции", L"System Options"));
    sysMenu->addAction(QT(L"Показать логи приложения", L"Show Application Logs"), []() { LaunchBin(L"app_log_window.exe"); });
    sysMenu->addAction(QT(L"Настройки автозапуска", L"Autostart Settings", L"Paramètres de démarrage"), []() { LaunchBin(L"autostart_settings.exe"); });
    // sysMenu->addAction(QT(L"Очистка кеша", L"Clear Cache", L"Vider le cache"), []() { utils::CleanDataDirectory(); });
    sysMenu->addAction(QT(L"Открыть папку проекта", L"Open Project Folder", L"Ouvrir le dossier du projet"), []() { utils::OpenProjectFolder(); });
    sysMenu->addAction(QT(L"Создать ярлык на рабочем столе", L"Create Desktop Shortcut", L"Créer un raccourci sur le bureau"), []() { utils::CreateDesktopShortcut(); });
    sysMenu->addAction(QT(L"Параметры прокси-сервера", L"Proxy Settings"), []() { utils::OpenBrowserProperties(); });

    static bool commsDnsActive = false;
    sysMenu->addAction(
        commsDnsActive
            ? QT(L"Сбросить Comms DNS (По умолчанию)", L"Reset Comms DNS (Default)")
            : QT(L"Установить Comms DNS (IPv4)", L"Set Comms DNS (IPv4)"),
        [&]() {
            commsDnsActive = !commsDnsActive;
            sc.SetDns(commsDnsActive ? "comms" : "reset");
            RebuildTrayMenu();
        });

    auto* langMenu = sysMenu->addMenu(QT(L"Язык интерфейса", L"Language", L"Langue"));
    std::string curLang = sc.config.getString("language", "auto");
    struct LangEntry { const char* code; QString name; };
    std::vector<LangEntry> langEntries = {
        { "auto", QT(L"Авто (Система)", L"Auto (System)", L"Auto (Système)") },
        { "ru", "Русский" },
        { "en", "English" },
        { "fr", "Français" }
    };
    for (const auto& le : langEntries) {
        auto* lAct = langMenu->addAction(le.name);
        lAct->setCheckable(true);
        lAct->setChecked(curLang == le.code);
        std::string c(le.code);
        QObject::connect(lAct, &QAction::triggered, [c]() {
            auto& ctrl = controller::ServiceController::Instance();
            ctrl.config["language"] = c;
            config::SaveConfig(ctrl.config);
            utils::SetLanguage(c);
            if (g_win) g_win->retranslateUi();
            RebuildTrayMenu();
        });
    }

    if (isEn) {
        auto* ruAct = sysMenu->addAction("Enable unsupported features (for RU region)");
        ruAct->setCheckable(true);
        ruAct->setChecked(sc.config.getBool("enable_ru_features", false));
        QObject::connect(ruAct, &QAction::triggered, []() {
            auto& ctrl = controller::ServiceController::Instance();
            ctrl.config["enable_ru_features"] = !ctrl.config.getBool("enable_ru_features", false);
            config::SaveConfig(ctrl.config);
            RebuildTrayMenu();
        });
    }

    sysMenu->addSeparator();
    std::string uiType = sc.config.getString("ui_type", "tray");
    sysMenu->addAction(uiType == "window"
        ? QT(L"Интерфейс: Окно (Приложение)", L"Interface: Window (App)")
        : QT(L"Интерфейс: Трей (По умолчанию)", L"Interface: Tray (Default)"),
        [&]() {
            std::string next = (sc.config.getString("ui_type", "tray") == "tray") ? "window" : "tray";
            sc.config["ui_type"] = next;
            config::SaveConfig(sc.config);
            if (next == "window") ui::ShowMainWindow();
            else if (g_win) g_win->hide();
            RebuildTrayMenu();
        });

    g_trayMenu->addSeparator();
    g_trayMenu->addAction(QT(L"Перейти в простой режим", L"Switch to Simple Mode"), []() { g_simpleMode = true; RebuildTrayMenu(); });
    g_trayMenu->addAction(QT(L"Перезапуск", L"Restart", L"Redémarrer"), []() { controller::ServiceController::Instance().RestartApp(); });
    g_trayMenu->addAction(QT(L"Выход", L"Exit"), []() { controller::ServiceController::Instance().ExitApp(); g_app->quit(); });
}

} // namespace

namespace ui {

bool InitTrayAndMainWindow(HINSTANCE, bool showMainOnStart) {
    static int argc = 1;
    static char arg0[] = "ToInet.exe";
    static char* argv[] = { arg0, nullptr };
    g_app = new QApplication(argc, argv);
    g_app->setQuitOnLastWindowClosed(false);

    g_win = new MainWindow();

    g_tray = new QSystemTrayIcon(g_win);
    std::wstring icoPath = utils::GetBaseDir() + L"\\icon.ico";
    if (utils::FileExistsW(icoPath)) g_tray->setIcon(QIcon(QS(icoPath)));
    g_tray->setToolTip("ToInet");

    g_trayMenu = new QMenu();
    g_trayMenu->setStyleSheet(R"(
        QMenu {
            background-color: #252525;
            color: #FFFFFF;
            border: 1px solid #3c3c3c;
        }
        QMenu::item:selected { background-color: #005FB8; }
    )");
    QObject::connect(g_trayMenu, &QMenu::aboutToShow, []() { RebuildTrayMenu(); });

    QObject::connect(g_tray, &QSystemTrayIcon::activated, [](QSystemTrayIcon::ActivationReason r) {
        if (r == QSystemTrayIcon::Trigger || r == QSystemTrayIcon::DoubleClick || r == QSystemTrayIcon::Context) {
            std::string uiType = controller::ServiceController::Instance().config.getString("ui_type", "tray");
            if (uiType == "window") {
                ShowMainWindow();
            } else {
                RebuildTrayMenu();
                g_trayMenu->popup(QCursor::pos());
            }
        }
    });
    g_tray->show();

    controller::ServiceController::Instance().SetStatusCallback([]() { RefreshUiState(); });

    g_timer = new QTimer();
    QObject::connect(g_timer, &QTimer::timeout, []() {
        controller::ServiceController::Instance().UpdateStatus();
    });
    g_timer->start(2000);

    bool showWin = showMainOnStart || (controller::ServiceController::Instance().config.getString("ui_type", "tray") == "window");
    if (showWin) ShowMainWindow();
    return true;
}

int RunEventLoop() {
    return g_app ? g_app->exec() : 0;
}

void ShowMainWindow() {
    if (!g_win) return;
    g_win->showNormal();
    g_win->activateWindow();
    g_win->raise();
    g_win->updateUiState();
}

void RefreshUiState() {
    if (!g_win) return;
    QMetaObject::invokeMethod(g_win, []() {
        if (g_win) g_win->updateUiState();
    }, Qt::QueuedConnection);
}

void CleanupTray() {
    if (g_tray) g_tray->hide();
}

} // namespace ui
