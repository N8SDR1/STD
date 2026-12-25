// Copyright (C) 2026 Rick Langford (N8SDR)
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ClockCheck.h"
#include "TimeCheck.h"
#include "LiveTx.h"
#include "MaEngine.h"
#include "MacroFile.h"
#include "Needed.h"
#include "QsoCapture.h"
#include "QsoLog.h"
#include "RstMeter.h"
#include "rade/RadeLink.h"
#include "rade/RateConvert.h"

#include <QByteArray>
#include <QHash>
#include <QIcon>
#include <QElapsedTimer>
#include <QMainWindow>
#include <QSet>
#include <QString>
#include <QVector>

#include <initializer_list>
#include <memory>
#include <vector>

class QCloseEvent;
class QDialog;
class QEvent;

class Ft8Decode;
class HellEngine;
class SpeechReader;
class SpeechInput;
class SpeechModelDownload;
class SpeechRecognizer;
class DominoEngine;
class ThorEngine;
class MfskEngine;
class Mt63Engine;
class OliviaEngine;
class PskEngine;
class RttyEngine;
class WefaxEngine;
class SstvEngine;
class SstvTxPanel;
class Js8Engine;
class WsprEngine;
class PskUploader;
class WsprNetUploader;
class UpdateChecker;
class WxFeed;
class DxpedPanel;
class HotList;
class HotListBar;
struct DxpedEntry;
struct DxSpot;
class Callbook;
struct CallbookRecord;
class ModeProfile;
class QAction;
class QDockWidget;
class QResizeEvent;
class QShowEvent;
class QToolBar;
class StatusStrip;
class QrvClient;
class QsoLog;
class TciClient;
class WaterfallWidget;

// Square window icon cropped from resources/std-icon.jpg, at the sizes a
// window manager asks for. A single large file often never reaches _NET_WM_ICON.
QIcon stdIcon();

class MainWindow : public QMainWindow {
public:
  explicit MainWindow(QWidget* parent = nullptr);
  // Self-test plants a call on Tx1–Tx5. It does not key and does not send START.
  void placeAnswer(const QString& call);
  // How needed the station sending this message is (Mark Needed Stations).
  Need needFor(const QString& message) const;
  // The worked list: STD's ADIF, plus another ADIF or SDRLogger+ when chosen.
  QStringList workedSources() const;
  // True while the worked list is being read on a pool thread.
  bool workedListLoading() const;
  // Puts the waterfall RHI widget in the tree before the window is shown.
  void primeGraphics();
  // Self-test: RADE TX through STD's own 48 kHz output path, decoded back.
  // Empty when it syncs and reads the callsign; otherwise what failed.
  QString radeTxLoopback(bool v2 = false);

protected:
  void showEvent(QShowEvent* event) override;
  void resizeEvent(QResizeEvent* event) override;
  void closeEvent(QCloseEvent* event) override;
  bool eventFilter(QObject* watched, QEvent* event) override;

private:
  void buildBrandBar();
  void buildDocks();
  void buildMenus();
  void arrangeDefault();
  void resizeToHero();
  void showAbout();
  void showGuide();
  void tuneActiveBand();
  void activateDigitalMode(const QString& modeName);
  // DXpeditions double-click: that DXpedition's band and digital mode.
  // Moves the dial only; never keys, never sends START.
  void dxpedTune(const DxpedEntry& entry);
  void clearModePanes(const QString& previous, const QString& next);
  void cycleDigitalMode();
  void offerLayoutSave();
  void captureLayoutBaseline();
  void openRadioDialog();
  void syncConnectOptions();
  void maybeAutoConnect();
  void applyMonitorLabel();
  void applyDxOptions();
  void applyTextStyle();
  void refreshDecodeHeader();
  void reloadMacros();
  void loadMacroStore();
  void storeMacros();
  void showMacroSet();
  void openMacroFile(QWidget* parent = nullptr);
  void saveMacroFile(QWidget* parent = nullptr);
  void insertMacro(int index);
  void cycleMacroBank(int step);
  void openTimeDialog();
  void openMacrosDialog(int index = -1);
  void openNetworkDialog();
  void openQrvBoard();
  void refreshQrvBoard();
  void syncQrv();
  void openUserDialog();
  void openWeatherDialog();
  void openLookupDialog();
  void sendLoggerStatus();
  void loggerRequest(const QsoLog::UdpRequest& request);
  void callbookAnswered(const QString& asked, const CallbookRecord& record, const QString& error);
  // RADE: name and town of a station clicked or heard, on the RADE screen.
  void lookupRadeStation(const QString& call);
  void radeLookupAnswered(const QString& asked, const CallbookRecord& record, const QString& error);
  void openLogDialog();
  void backupSettings();
  void importSettings();
  void backupLogbook();
  void exportAdif();
  QString logbookPath() const;
  void rememberQso(const QString& call, const QString& grid, const QString& theirReport, bool fresh,
                   const QString& rxMessage = QString());
  QString maybeLogQso(const QString& sent);
  void applyStationLock();
  void setReceivePlaceholder(bool connected);
  void showRadioDown(const QString& error);
  void showRadioUp(const QString& host, quint16 port);
  void showDial(qint64 hz);
  void refreshDialBox();
  void placeDialBox(bool js8);

  QWidget* makeTextPanel(const QString& editName, const QString& placeholder,
                         bool readOnly, const QString& note);
  QWidget* makeReceivePanel();
  void placeDockTitle(QDockWidget* dock, const QString& title, std::initializer_list<const char*> buttons);
  void applyMacroBar();
  void showKeyboardReceive(const QString& mode);
  void applyRadePlaybackVolume(int percent);
  // Pushes the Mic NR and BW expand boxes to the codec when they change.
  void applyRadeOptions();
  // FreeDV Reporter follows RADE mode, the dial and TX. now skips the
  // half-second throttle.
  void updateFreedvReporter(bool now);
  // RADE activity scan over the FreeDV Reporter calling dials.
  void startRadeScan();
  void stopRadeScan(const QString& why);
  void radeScanTick();
  void radeScanTune();
  // Green RX while receiving, amber while the over ends.
  void refreshRadeRxChip();
  void radeRxClicked();
  void tuneRadeStation(qint64 hz);
  void showFreedvStations();
  void onFreedvQsy(const QString& station, qint64 hz, const QString& note);
  void logRadeContact(const QString& station, const QString& grid, int snr, qint64 hz);
  void applyRadeCapture(const QString& id);
  void applyRadeOutput(const QString& id);

  // JS8 operating screen (MainWindowJs8.cpp). Shown only in JS8 mode.
  struct Js8BandRow {
    int offset = 0;
    QString message;
    QString from;
    int snr = 0;
    qint64 lastMs = 0;
    bool open = false;  // waiting for the frame that ends the message
  };
  struct Js8CallRow {
    QString call;
    QString grid;
    int snr = 0;
    int offset = 0;
    qint64 lastMs = 0;
  };
  // WEFAX stations pane (MainWindowWefax.cpp). Shown only in WEFAX mode.
  QWidget* makeWefaxStations(QWidget* parent);
  void paintWefaxStations();
  int wefaxRegion() const;
  void showWefaxState();
  void wefaxAutoSaveNow();
  void installWefaxClick(QLabel* view);
  QWidget* makeJs8Strip(QWidget* parent);
  QWidget* makeJs8Receive(QWidget* parent);
  QWidget* makeJs8Actions(QWidget* parent);
  void wireJs8();
  void showJs8Layout(bool on);
  void tickJs8();
  void js8FrameIn(const QString& text, int snrDb, int freqHz, bool last);
  void js8Finish(const Js8BandRow& row);
  void js8ConversationLine(const QString& text, const QColor& color, int offsetHz);
  void js8NoteSent(const QString& text);
  void js8Compose(const QString& text, bool send);
  void js8Select(const QString& call);
  void clearJs8Activity();
  // QSO bar for the keyboard modes (MainWindowQso.cpp).
  QWidget* makeQsoBar(QWidget* parent);
  // Contest mode for the keyboard modes (MainWindowContest.cpp).
  QWidget* makeContestRow(QWidget* parent);
  bool contestActive() const;
  void applyContestRow();
  void openContestDialog();
  void sendContestMessage(int index);
  void updateContestDupe();
  void contestLogged(const QString& call, qint64 dialHz);
  bool contestKey(QObject* watched, class QKeyEvent* key);
  void sendMacroText(const QString& body, int index);
  void clearQsoBar();
  QString logQsoBar();
  QHash<QString, QString> qsoBarTags() const;
  void qsoBarPut(const QString& field, const QString& word);
  void qsoCallChanged(const QString& text);
  void qsoScanRx(const QString& text);
  void showQsoSuggestions();
  void qsoLookupCall(const QString& call);
  bool acceptQsoSuggestion(QObject* field);
  void showQsoRstTag();
  void qsoSmeter(double dbm);
  void installQsoRxPicker(class QTextEdit* echo);
  MacroContext macroContext() const;
  void runMacroActions(const MacroPlan& plan);
  void macroSendFinished(bool completed);
  void cancelMacroRepeat(const QString& why);
  void renameMacroBank();
  void flashQsoFields(const QStringList& labels);
  void paintJs8Activity();
  void revealSentEcho();
  void consumeSentKeyboardText();
  // Live keyboard TX (PSK, QPSK, RTTY): keep at least ahead samples queued,
  // taking characters off the front of the TX box as they are encoded.
  void topUpLiveTx(int ahead);
  bool liveTxActive() const { return txLive_ != nullptr; }
  void logLiveTx();
  void breakHellEchoLine(bool onlyIfSent);
  void appendTxEcho(const QString& text);
  void appendRxEcho(const QString& text);
  QWidget* makeMacroRow();
  void refreshDecodes();
  void applyChannelWidth();
  void applyHellReverse();
  void applyHellSquelch();
  void applyAfc();
  void syncWfHellControls();
  void alignDecodeHeader();
  void alignWsprHeader();
  void setUserTx(bool on);
  void setTune(bool on);
  void haltTx();
  void stopTune(bool uncheck);
  void pumpUserTx();
  void onTxPull(int sampleRateHz, int length, int channels);
  void ensureRadeCodec();
  void closeRadeCodec();
  void beginRadeTx();
  void pumpRadeTx();
  void pushRadeRealtime();
  void fillRadeTx(float* dst, int frames, int rate);
  void pushRadeRx(const float* samples, int count, int rate);
  void playRadePcm(const float* samples, int count);
  void fillTune(float* dst, int frames);
  void fillWave(float* dst, int frames, int step);
  void sendTxBlock(const float* mono, int frames, int rate, int channels);
  bool slotShouldEnd(const QString& mode) const;
  void pushRealtimeTx();
  void stopUserTx(bool uncheck);
  void setTxStatus(const QString& text);
  void loadReplyFromLine(int line, bool rxList = false);
  void qsyDecodeLine(int line, bool rxList = false);
  void markWaterfallTx();
  void refreshTxFields();
  void refreshTxChrome();
  void selectTxSlot(int index);
  int selectedTxSlot() const;
  bool periodReady(const QString& mode);
  bool halfIsFirst(const QString& mode) const;
  bool txHalfOpen(const QString& mode) const;
  int periodLengthMs(const QString& mode) const;
  int utcIntoPeriodMs(int periodMs) const;
  int txGuardMs(const QString& mode) const;
  bool theirHalfIsFirst(const QString& mode, const QString& stamp) const;
  bool slotStillOpen(const QString& mode) const;
  bool sequencedMode(const QString& mode) const;
  bool textIs73(const QString& text) const;
  bool triesExhausted() const;
  bool cnsOn() const;
  bool cqOnFreeOn() const;
  QString txSlotName() const;
  void armAnswerSlot(const QString& stamp, int msgPos);
  void armUserTx();
  void retargetLiveTx();
  bool rebuildTxWave();
  void saveSstvTxCopy();
  QString logSstvQso();
  void finishTxPass();
  void appendQso(const QString& side, const QString& text);
  void noteTheirReply(const QString& time, int db, const QString& message);
  void applyTheirReply(const QString& time, int db, const QString& message);
  void enqueueCaller(const QString& call, int db, int dist, int slot = 1);
  bool queueFollows() const;
  // MSHV Multi Answering engine (MA Std / MA DX) for FT8, FT4, FT2, Q65.
  bool maActive() const { return ma_.active(); }
  QString maDistanceText(const QString& km) const;
  void mirrorMaOnTxLines();
  void syncMaEngine();
  bool maRestrictedDial() const;
  void logMaQsos(const QVector<MaEngine::Logged>& done);
  // MSHV xplaymessage delay before the first symbol, in ms.
  int txStartLeadMs(const QString& mode) const;
  void startQueueHead(const QString& time);
  // Removes the station just finished from Queue and Now. A later decode
  // does not put that call back; CLR Queue, CLR Now, or a clicked answer does.
  void dropWorkedCall();
  void addTypedQueue();
  void deleteQueueRow(bool nowList);
  void promoteNow();
  void sortQueue();
  void paintMultiLists();
  void syncCqEditor(bool stock);
  void flipMaxPeriods();
  int txActivityId() const;
  QString serialText() const;
  // Why the selected contest can't be sent as set up, or empty. Field Day
  // and roundup exchanges must pack into a 77-bit message, and EU VHF needs
  // a 6-character locator in Options → User.
  QString contestSetupProblem() const;
  void advanceLoggedSerial();
  void openContestTags();
  // Options -> Speech: read received text aloud on a chosen sound device.
  void openSpeechDialog();
  void applySpeechSettings();
  bool speechWanted() const;
  // Talk chip: record the chosen mic while held (or between clicks).
  void startTalk();
  void endTalk();
  QString composedCq(const QString& kind) const;
  QString transmitMessage() const;
  QString wsprOutbound() const;
  int wsprTxPct() const;
  void maybeWsprHop();
  void beginWsprTune();
  // DIGU and vfo:0,0 when the radio is open. Does not key. START is never sent.
  void qsyDial(qint64 hz);
  QString stationCall() const;
  QString stationGrid() const;
  void openPskReporterMap() const;
  void openWsprnetReports() const;
  void noteDecodeSpot(const QString& mode, const QString& message, int db, int audioHz,
                      const QString& dt = QString(), const QString& utc = QString());
  void checkForUpdates(bool manual);
  void onUpdateAvailable(const QString& tag, const QString& url, const QString& body);
  void onNoUpdate();
  void onUpdateCheckFailed(const QString& reason);
  void openDecodeFilters();
  bool keepDecode(const QString& message) const;
  QString distanceText(const QString& message) const;
  void saveModeLayout(bool force = false);
  bool restoreModeLayout();
  void openNamedLayouts();
  void saveNamedLayout(int slot, const QString& name);
  bool recallNamedLayout(int slot);
  void rememberModeTone();
  void applyModeTone();
  void ensureWorkedCalls() const;
  // AD1C cty.dat: the operator's copy in the data folder, else the one built in.
  const CtyTable& ctyTable() const;
  // The ADIF band STD is on now ("20m"), or empty.
  QString currentAdifBand() const;
  void applyWorkedSource();
  void loggedQso();
  // Who heard me (PSK Reporter): the status bar chip and its list.
  void showHeard();
  void openHeardList(const QPoint& at);

  struct DecodeRow {
    QString time;
    int db = 0;
    QString dt;
    QString message;
    int freqHz = 0;
    // MSK144 and MSKMS: MSHV's DF, Navg, Bit err, and Eye columns.
    bool msk = false;
    int df = 0;
    int navg = 0;
    int bitErrors = 0;
    QString eye;
    // A drawn line between periods. Not a decode, and a click does nothing.
    bool gap = false;
  };
  // MSK extras arrive just before the matching decoded() line.
  QHash<QString, DecodeRow> mskPending_;
  class MskPingDisplay* mskDisplay_ = nullptr;
  QWidget* makeMskPanel();
  void applyMskOptions();

  QToolBar* brandBar_ = nullptr;
  WaterfallWidget* waterfall_ = nullptr;
  ModeProfile* profile_ = nullptr;
  StatusStrip* statusStrip_ = nullptr;
  ClockCheck clock_;
  // The internet time check, and signals that show but do not decode.
  enum class TimeAsk { Startup, Operator, NoDecodes, ClockMoved };
  TimeCheck* time_ = nullptr;
  NoDecodeWatch noDecode_;
  TimeAsk timeAsk_ = TimeAsk::Startup;
  bool timeRetried_ = false;
  // While the chip shows a server's answer: has the clock been set since?
  QTimer* clockMoved_ = nullptr;
  QElapsedTimer clockSince_;
  qint64 clockWallMs_ = 0;
  TciClient* tci_ = nullptr;
  QrvClient* qrv_ = nullptr;
  QDialog* qrvBoard_ = nullptr;
  Ft8Decode* ft8_ = nullptr;
  HellEngine* hell_ = nullptr;
  SpeechReader* speech_ = nullptr;
  // Hot list announcements: their own voice on the Options → Speech output
  // device, not muted by read-back, the mode, TX, or RADE.
  SpeechReader* hotVoice_ = nullptr;
  SpeechInput* talkIn_ = nullptr;
  SpeechInput* radeMic_ = nullptr;
  class RadeSpeaker* radeSpeaker_ = nullptr;
  RadeLink rade_;
  RateConvert radeRxConv_;
  RateConvert radeAnalogConv_;
  SincTable radeTxKernel_;
  std::vector<float> radeModem_;
  double radeRead_ = 0;
  bool radePrimed_ = false;
  int radeHeardSeq_ = 0;
  int radeOptions_ = -1;
  class FreeDvReporter* freedvReporter_ = nullptr;
  qint64 freedvReporterMs_ = 0;
  qint64 radeSyncReportMs_ = 0;
  float radeLastSyncSnr_ = 0.0f;  // SNR while last in sync; the end-of-over comes as sync drops
  class QTimer* radeScanTimer_ = nullptr;
  bool radeScanOn_ = false;
  bool radeScanTuning_ = false;
  int radeScanIndex_ = -1;
  qint64 radeScanTuneMs_ = 0;
  qint64 radeScanSyncMs_ = 0;
  int radeRxState_ = -1;
  bool txRade_ = false;
  bool radeStopping_ = false;
  bool radeFinished_ = false;
  bool radeCodecReady_ = false;
  bool radeWasSync_ = false;
  bool radeSpeakerFail_ = false;
  int radeOpenV2_ = -1;
  int radeOpenNoBpf_ = -1;
  int radePushed_ = 0;
  qint64 radeTailMs_ = 0;
  qint64 radeOriginMs_ = 0;
  qint64 radeMeterMs_ = 0;
  qint64 radeTxBeganMs_ = 0;
  bool radeTxLimitWarned_ = false;
  qint64 radeOpenTryMs_ = 0;
  // Auto RX offset on the decoder input, from -30 to 0 dB. 0 leaves it alone.
  double radeRxAutoDb_ = 0;
  float radeRxPeakDb_ = -120.0f;
  float radeRxShownDb_ = -120.0f;
  bool radeRxShownClip_ = false;
  qint64 radeRxAutoAt_ = 0;
  QString radeSpeakerId_;
  SpeechModelDownload* modelDl_ = nullptr;
  SpeechRecognizer* recognizer_ = nullptr;
  void insertHeardText(const QString& heard, const QString& error);
  void installTalkMenu(class QPlainTextEdit* box);
  bool talkActive_ = false;
  QVector<MacroSlot> macros_;
  int macroBank_ = 0;
  QString macroFile_;
  bool macrosDirty_ = false;
  // A keyed macro's <LOG>, <CLRQSO> and the rest, run when its text is sent.
  bool macroAfterPending_ = false;
  MacroPlan macroAfter_;
  int macroAfterIndex_ = -1;
  // <TIMER:NN>: the macro waits NN s after it ends, then goes again.
  QTimer* macroRepeatTimer_ = nullptr;
  int macroRepeatIndex_ = -1;
  QString macroHeardTail_;  // received text since the repeat was armed
  QAction* autoConnectAction_ = nullptr;
  QAction* autoMonitorAction_ = nullptr;
  bool autoMonitor_ = true;
  bool showTime_ = true;
  bool showFreq_ = true;
  bool showDist_ = true;
  bool qsyOnDecode_ = true;
  bool distMiles_ = true;
  bool filtersOn_ = false;
  bool filterCq_ = false;
  bool filterCq73_ = false;
  QString filterText_;
  QString filterHideCall_;
  QString filterHidePrefix_;
  bool filterQsoB4_ = false;
  bool hideContinent_[7] = {};
  mutable QSet<QString> workedCalls_;
  mutable QString workedPath_;
  class LoggerFeed* loggerFeed_ = nullptr;
  QString loggerFeedError_;
  class HeardWatch* heard_ = nullptr;
  QString shownBand_;  // the band the HEARD chip and Need column were last drawn for
  mutable WorkedIndex workedIndex_;
  mutable CtyTable cty_;
  mutable bool ctyLoaded_ = false;
  bool markNeeded_ = false;
  bool colorMyCall_ = true;
  QColor myCallColor_{0xE0, 0x40, 0xC8};
  // MSHV's second list: lines on the RX marker, and lines that contain our call.
  bool twoDecodeLists_ = false;
  int rxFreqFrom_ = 0;
  mutable qint64 workedStamp_ = 0;
  mutable qint64 workedSize_ = -1;
  mutable bool workedLoading_ = false;
  mutable bool workedAgain_ = false;
  bool clearEachPeriod_ = false;
  bool separatePeriods_ = false;
  int maxSignals_ = 0;
  QString lastPeriod_;
  float rxGain_ = 1.0f;
  std::vector<float> rxScaled_;
  QString layoutMode_ = QStringLiteral("FT8");
  QByteArray layoutBaseline_;
  QList<double> layoutBaselineShares_;
  bool layoutBaselineParsed_ = false;
  int layoutEpoch_ = 0;
  bool layoutBaselinePending_ = false;
  bool layoutReady_ = false;
  bool layoutGuard_ = false;
  QVector<DecodeRow> decodes_;
  QString dialText_ = QString::fromUtf8("—");
  QString radioSide_;
  qint64 liveDialHz_ = 0;
  MaEngine ma_;
  QDockWidget* waterfallDock_ = nullptr;
  QDockWidget* receiveDock_ = nullptr;
  QDockWidget* transmitDock_ = nullptr;
  QDockWidget* macroDock_ = nullptr;
  QDockWidget* statusDock_ = nullptr;
  QDockWidget* dxpedDock_ = nullptr;   // View → DXpeditions, hidden until opened
  DxpedPanel* dxped_ = nullptr;
  HotList* hot_ = nullptr;          // View → Hot list
  HotListBar* hotBar_ = nullptr;    // the hot list on the top bar, right of the dial
  void offerCall(const QString& call);  // QSO bar call, or the clipboard
  void openHotList();
  void applyHotBar();
  QString hotWhere(const QString& mode, int db) const;
  // A decode or received text for the hot list, with this band, mode, and dial.
  void noteHot(const QString& text, const QString& mode, int db, bool stream);
  // Double-click a hot list call: where it was heard, else its DXpedition.
  void hotTune(const QString& call);
  // A cluster spot of a watched DXpedition: mark it on the hot list.
  void noteSpot(const QString& call, const DxSpot& spot);
  // FT8/FT4/FT2 clock check from the decode DTs. Shows the status bar chip.
  void noteClock(const QString& time, const QString& dt);
  void showClock();
  void setupTimeCheck();
  void askTime(TimeAsk why);
  void timeAnswered(bool ok);
  // The dial for a spot: the band's dial for the mode when the spot is
  // within 4 kHz of it, else the spot itself (its kHz for the FT modes,
  // 1500 Hz off for the keyboard modes). 0 when STD does not run the mode.
  qint64 spotDialHz(const DxSpot& spot, const QString& mode) const;
  // Move STD to a spot's band, mode, and dial. False when STD does not run
  // the spot's mode. Nothing keys.
  bool tuneToSpot(const QString& who, const DxSpot& spot, int superHound);
  qint64 hotDialHz() const;
  bool heroSized_ = false;
  bool headerAlignQueued_ = false;
  QTimer* txTimer_ = nullptr;
  std::vector<float> txSamples_;
  int txCursor_ = 0;
  int txHold_ = 0;
  bool txKeySent_ = false;
  bool txTune_ = false;
  double txTunePhase_ = 0.0;
  int txTuneHz_ = 1500;
  qint64 txTuneStartMs_ = 0;
  int txTuneLimitMs_ = 0;
  struct QueuedCall {
    QString call;
    int db = 0;
    int dist = 0;
    // Tx slot to send when this call reaches the front. 1 is the report.
    int slot = 1;
  };

  QsoLog* qsoLog_ = nullptr;
  QString qsoCall_;
  QString qsoRxMessage_;
  QString qsoGrid_;
  QString qsoRstRcvd_;
  qint64 qsoStartedMs_ = 0;
  qint64 qsoBarOnMs_ = 0;
  QString qsoBarLastCall_;
  // Smart capture: what their text said, offered in empty QSO bar fields.
  QString qsoRxTail_;
  QsoHints qsoHints_;
  QHash<QString, QString> qsoSuggest_;  // field object name -> offered value
  // Log memory: fields filled from earlier QSOs, until the operator edits them.
  QsoMemory qsoMemory_;
  QsoHistory qsoHistory_;
  QHash<QString, QString> qsoFromLog_;
  QString qsoBarLastRecord_;
  double qsoPeakDbm_ = -1.0e9;
  bool qsoRstAuto_ = true;
  qint64 qsoMeterMs_ = 0;
  double qsoMeterDbm_ = 0.0;
  RstMeter qsoRstMeter_;
  bool qsoLogged_ = false;
  // Start stamp of the multi-answer row already written, so the 73 does not log again.
  QString maLogStarted_;
  // Contest mode: their exchange read from received text, and the dupes.
  QString contestHeard_;
  QSet<QString> contestDupes_;
  QString contestDupeSource_;  // log path, contest, and session it was read for
  QDateTime contestDupeStamp_;
  QString txHisCall_;
  QString txReport_;
  // MSKMS duration-strength reports from the last ping of each call.
  QHash<QString, QString> mskmsReports_;
  QString sequencedReport(int db, const QString& call) const;
  QString txQrg_;
  QVector<QueuedCall> txQueue_;
  QVector<QueuedCall> txNow_;
  // Calls removed by 73 or by Periods / Max Time. Skipped by the auto queue
  // so the tail of that QSO does not fill the list again.
  QVector<QString> txFinishedCalls_;
  bool txFreeArmed_ = false;
  bool txLoggedThisPass_ = false;
  int txPeriodMark_ = -1;
  bool txSequence_ = false;
  bool txJoinOpen_ = false;
  bool txRetargeted_ = false;
  bool txCqFreeLatched_ = false;
  // True after an answer to this station has gone on the air. Further
  // callers wait in the queue until Periods, Max Time, or 73.
  bool txWorkStarted_ = false;
  // Their reply arrived. The period count starts over, as MSHV resets
  // the per-station try clock.
  bool txAnswered_ = false;
  int txTries_ = 0;
  qint64 txSeqStartMs_ = 0;
  qint64 txPlayOriginMs_ = 0;
  qint64 txLastPullMs_ = 0;
  qint64 txGuardDeadlineMs_ = 0;
  qint64 txPeriodEndMs_ = 0;
  int txTuneSent_ = 0;
  int txSymbolSamples_ = 0;
  QString txSentText_;
  // JS8 snapshot taken when TX is pressed. One frame leaves per 15 s
  // period; txJs8Next_ is how far into that snapshot has already gone out.
  QString txJs8Text_;
  QString txJs8Part_;
  int txJs8Next_ = 0;
  int txJs8Pending_ = 0;
  int txEchoCount_ = 0;
  bool txTextFinished_ = false;  // the whole keyboard text went out
  std::unique_ptr<LiveTextTx> txLive_;
  bool txLiveEnding_ = false;  // TX pressed again: send the box, then the tail
  bool txLiveClosed_ = false;  // the tail is queued; nothing more is added
  bool txLiveLogged_ = false;
  qint64 txLiveTextMs_ = 0;  // last character taken from the box, or keydown
  int txSampleBase_ = 0;  // txCursor_ of txSamples_[0] once the front is trimmed
  int txEchoSamples_ = 0;
  std::vector<int> txEchoAt_;
  RttyEngine* rtty_ = nullptr;
  PskEngine* psk_ = nullptr;
  OliviaEngine* olivia_ = nullptr;
  Mt63Engine* mt63_ = nullptr;
  MfskEngine* mfsk_ = nullptr;
  DominoEngine* domino_ = nullptr;
  ThorEngine* thor_ = nullptr;
  WefaxEngine* wefax_ = nullptr;
  SstvEngine* sstv_ = nullptr;
  SstvTxPanel* sstvTx_ = nullptr;
  qint64 sstvProgressMs_ = 0;
  size_t sstvPictureSamples_ = 0;
  // The last SSTV ADIF record built by Log (for the self-test).
  QString sstvLastRecord_;

public:
  QString sstvLastRecord() const { return sstvLastRecord_; }

private:
  Js8Engine* js8_ = nullptr;
  QVector<Js8BandRow> js8Band_;
  QHash<QString, Js8CallRow> js8Calls_;
  QString js8Selected_;
  QTimer* js8Clock_ = nullptr;
  int js8LastAgeMinute_ = -1;
  QString wsprLastUtc_;
  QString wefaxLastSaved_;
  WsprEngine* wspr_ = nullptr;
  int wsprHopMark_ = -1;
  bool wsprHopTune_ = false;
  PskUploader* spots_ = nullptr;
  WsprNetUploader* wsprnet_ = nullptr;
  UpdateChecker* updates_ = nullptr;
  WxFeed* wx_ = nullptr;  // <WX> macro weather
  Callbook* callbook_ = nullptr;  // QRZ or HamQTH, Options -> Lookup
  bool callbookAsked_ = false;    // the QSO bar is waiting for an answer
  QString radeLookupFor_;         // the station on the RADE lookup line
  QTimer* callbookWait_ = nullptr;  // waits for the call to stop changing
  QString callbookFor_;  // the QSO bar call being looked up
  QAction* updateAction_ = nullptr;
  QString pendingUpdateUrl_;
  bool updateCheckManual_ = false;
  QVector<DecodeRow> shownDecodes_;
  QVector<DecodeRow> shownRxDecodes_;
};

// QSO bar helpers (MainWindowQso.cpp).
// The TX box after the sent text is taken off the front. Unchanged when the
// box no longer starts with what was sent.
QString textAfterSent(const QString& have, const QString& sent, bool finished);
bool looksLikeCallsign(const QString& word);
QString rstFromDbm(double dbm, bool threeDigits);
