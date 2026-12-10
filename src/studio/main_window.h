#pragma once
// Janela principal: player de playlist (estilo Mitti).
//
//   ┌──────────────── barra de transporte (play, anterior/seguinte, GOTO, tempo) ───────┐
//   │  Playlist (cues)   │  Preview (decorrido / restante)  │  Inspector da cue       │
//   │                    ├──────────────────────────────────┤                          │
//   │                    │  Forma de onda (In/Out, saltar)  │                          │
//   └────────────────────┴──────────────────────────────────┴──────────────────────────┘

#include "engine_client.h"
#include "media_cache.h"
#include "playlist_view.h"
#include "system_stats.h"
#include "update_checker.h"
#include "vthost/core/countdown.h"
#include "vthost/core/project.h"

#include <QElapsedTimer>
#include <QMainWindow>
#include <QTimer>

#include <QPointer>
#include <QSet>

#include <deque>
#include <optional>
#include <string>

class CountdownServer;
class OscServer;
class TallyClient;
namespace vthost::osc { struct Message; }
class UpdateDialog;
class CountdownView;
class CountdownWindow;
class InspectorPanel;
class PreviewWidget;
class QAction;
class QLabel;
class QSlider;
class QSplitter;
class QStackedWidget;
class BlockInspector;
class QStackedWidget;
class QToolButton;
class WaveformView;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void buildUi();
    QWidget* buildTransportBar();
    void buildMenus();

    // Projecto
    void newProject();
    void openProject();
    bool saveProject();
    bool saveProjectAs();
    bool confirmDiscard();
    void loadFrom(const QString& path);
    void setProject(vthost::Project p, const QString& path);
    void markChanged();
    void pushToEngine();
    QString livePath() const;

    // Playlist
    void addMedia();
    void addFiles(int row, const QStringList& paths, const QString& block = QString());
    void deleteCue(int index);
    void deleteCues(const QList<int>& indices);
    void copySettings(int index);
    void pasteSettings(const QList<int>& selected);
    void duplicateCue(int index);
    void moveCue(int from, int to);
    void dropCue(int from, int before, const QString& block);
    void dropCues(const QList<int>& from, int before, const QString& block);
    // Blocos
    void newBlock(int withCue);           // cria um bloco (com essa cue, ou vazio se -1)
    void showBlockMenu(const QString& block, const QPoint& globalPos);
    void toggleBlock(const QString& block);
    void replaceFile(int index);
    void onIconClicked(int index, CueIcon icon, const QPoint& globalPos);
    void showCueMenu(int index, const QPoint& globalPos);
    void onCueEdited(const vthost::Cue& cue);
    void applyAnalysis(const QString& path); // grava loudness/pico medidos nas cues desse ficheiro
    void refreshPlaylist();
    void updateSelection();      // inspector + forma de onda da cue selecionada

    // Reprodução
    void playCue(int index, bool forceCut = false); // com SHIFT = corte
    void playPause();            // ESPAÇO
    void stopPlayback();
    void nextCue();
    void previousCue();
    void gotoRemaining(double seconds);
    void seekTo(double fileTime);
    void toggleLoopPlaylist();
    void setMasterVolume(double db);
    double playingMediaTime() const; // posição no ficheiro da cue no ar (-1 = nada)
    void thumbnailFromPlayhead();    // Ctrl+P / botão da câmara

    // Desfazer / refazer (Ctrl+Z / Ctrl+Shift+Z): instantâneos do projecto.
    void recordUndo();
    void clearUndo();
    void undo();
    void redo();
    void restoreSnapshot(const std::string& json);
    void updateUndoActions();

    // Countdown (preview, janela própria e página web na rede local)
    vthost::Countdown currentCountdown() const;
    int blockByOscId(const QString& arg, double num) const; // primeira cue do bloco, -1 se não houver
    void refreshCountdown();
    void openCountdownWindow();
    void showCountdownWebInfo();
    void applyCountdownServer();

    // Show
    void applyPreferences();
    void sendEngineSettings();
    void setShowMode(bool on);
    void openOutputs();

    // Motor
    void startEngine();
    void stopEngine();
    void restartEngine(); // reinicia e retoma o show (ex. outra placa gráfica)
    void onEngineConnection(bool connected);
    void onEngineStatus();

    // Definições e atualizações
    void openSettings(int tab = 0);
    void checkForUpdates(bool userInitiated);
    void onUpdateAvailable(const UpdateInfo& info);
    void showUpdateDialog();
    void installUpdate(const QString& installerPath, bool ask = true);
    void setUpdateLabel(const QString& html);

    void updateTitle();
    void updateEditingEnabled();
    int selectedCue() const;

    EngineClient* engine_ = nullptr;
    UpdateChecker* updater_ = nullptr;
    MediaCache* media_ = nullptr;
    bool updateCheckIsManual_ = false;
    std::optional<UpdateInfo> availableUpdate_; // última versão nova encontrada
    QString readyInstaller_;                    // instalador já descarregado e verificado
    bool downloading_ = false;
    QSet<QString> promptedVersions_;            // janela automática: uma vez por versão
    QPointer<UpdateDialog> updateDialog_;
    QLabel* updateLabel_ = nullptr;             // rodapé: "Versão X disponível — ver novidades"
    QTimer updateTimer_;                        // procura de 30 em 30 minutos

    vthost::Project project_;
    QString projectPath_;
    bool dirty_ = false;
    bool showMode_ = false;
    bool adoptedEngineProject_ = false;
    int playingCue_ = -1;
    QTimer pushTimer_;
    QTimer uiTimer_; // tempos no ecrã a ~25 fps (interpolados entre estados do motor)

    std::deque<std::string> undoStack_;
    std::deque<std::string> redoStack_;
    std::string undoBase_;
    QElapsedTimer lastUndoPush_;
    bool restoring_ = false;

    vthost::Countdown countdown_;
    QElapsedTimer countdownClock_;
    QTimer countdownTimer_;
    double statusMediaTime_ = 0.0; // posição no ficheiro no último estado

    QSplitter* mainSplit_ = nullptr;
    QSplitter* centerSplit_ = nullptr;
    PlaylistView* playlist_ = nullptr;
    PreviewWidget* preview_ = nullptr;
    WaveformView* waveform_ = nullptr;
    InspectorPanel* inspector_ = nullptr;
    BlockInspector* blockInspector_ = nullptr;
    std::optional<vthost::Cue> settingsClipboard_; // "Copiar definições"
    QStackedWidget* rightStack_ = nullptr;
    CountdownWindow* countdownWindow_ = nullptr;
    CountdownServer* countdownServer_ = nullptr;

    QToolButton* playBtn_ = nullptr;
    QToolButton* loopBtn_ = nullptr;
    QLabel* timecode_ = nullptr;
    QLabel* cueLabel_ = nullptr;
    QSlider* master_ = nullptr;
    QLabel* masterLabel_ = nullptr;
    QWidget* meter_ = nullptr;
    QToolButton* testBtn_ = nullptr;
    QLabel* engineLabel_ = nullptr;
    QLabel* infoLabel_ = nullptr;
    QLabel* webLabel_ = nullptr;
    QLabel* perfLabel_ = nullptr; // CPU, RAM, VRAM e fps (discreto, no rodapé)
    QTimer perfTimer_;
    SystemStats sysStats_;
    void updatePerf();

    // OSC (Bitfocus Companion, protocolo do Mitti)
    void applyOsc();
    void onOscMessage(const vthost::osc::Message& m);
    void sendOscState(bool force);
    QString cueOscId(int index) const;      // ID que o Companion vê: o ID escrito ou o número
    int cueByOscId(const QString& id) const;
    void showOscHelp();
    OscServer* osc_ = nullptr;

    // Misturador (vMix / ATEM): a cue armada (CUE) dispara quando o input vai para o ar.
    void applyTally();
    void updateArmed();
    void fireArmedCue();
    TallyClient* tally_ = nullptr;
    std::string armedCueId_;
    bool keepEngineOnClose_ = false; // a fechar para instalar uma atualização
    std::string watchedCueId_;  // cue disparada pelo misturador (ou a que se lhe seguiu sozinha)
    bool watchedSeen_ = false;  // já a vimos a tocar
    QElapsedTimer watchedSince_;
    void followTallyPlayback(const vthost::protocol::EngineStatus& s);
    QTimer oscTimer_;
    QString oscPlaylistSignature_;
    QAction* showModeAction_ = nullptr;
    QAction* undoAction_ = nullptr;
    QAction* redoAction_ = nullptr;
    QAction* loopAction_ = nullptr;
    QList<QWidget*> editWidgets_;
    QList<QAction*> editActions_;
};
