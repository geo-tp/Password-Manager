// No access to real USB, SD, NVS, a display or any stored credentials.
#include <cassert>
#include <iostream>
#include <set>
#include <States/VaultSession.h>
#include <Diagnostics/UsbProbe.h>
#include <Inputs/CardputerInput.h>
#include <Controllers/UtilityController.h>
#include <Controllers/EntryController.h>
#include <Selectors/FieldActionSelector.h>
#include <Transformers/JsonTransformer.h>
#include <Views/MockView.h>
#include <Views/PasswordLayout.h>
#include <utility/Keyboard/KeyboardReader/IOMatrix.h>
#include <utility/Keyboard/KeyboardReader/TCA8418.h>

// Inject only physical key positions. The real library translates modifiers.
void IOMatrixKeyboardReader::begin() {}
void IOMatrixKeyboardReader::update() {}
TCA8418KeyboardReader::TCA8418KeyboardReader(int) {}
Adafruit_TCA8418::~Adafruit_TCA8418() = default;
void TCA8418KeyboardReader::begin() {}
void TCA8418KeyboardReader::update() {}
struct Scan : KeyboardReader {
    void set(std::vector<Point2D_t> keys) { _key_list = keys; }
};
SdService::SdService() = default;
void LedService::showLed() {}
void LedService::clearLed() {}

static std::vector<hid_keyboard_report_t> reports;
static bool endpoint = false;
static size_t failAt = 0, resetAt = 0;
USBHID::USBHID() = default;
bool USBHID::addDevice(USBHIDDevice*, uint16_t) { return true; }
void USBHID::begin() { USB.hidStarted = true; }
void USBHID::end() { USB.hidStarted = false; }
bool USBHID::ready() { return endpoint; }
bool USBHID::SendReport(uint8_t id, const void* data, size_t len, uint32_t) {
    assert(id == HID_REPORT_ID_KEYBOARD && len == sizeof(hid_keyboard_report_t));
    reports.push_back(*static_cast<const hid_keyboard_report_t*>(data));
    if (reports.size() == resetAt) USB.event(nullptr, nullptr, 0, nullptr);
    return reports.size() != failAt;
}
esp_err_t arduino_usb_event_post(esp_event_base_t, int32_t, void*, size_t, TickType_t) { return 0; }
esp_err_t arduino_usb_event_handler_register_with(esp_event_base_t, int32_t, esp_event_handler_t, void*) { return 0; }

struct Sequence : IInput {
    std::string input;
    uint32_t tick = 0;
    char handler() override {
        assert(!input.empty()); // no hangs on incorrect control flow
        fakeMillis += tick;
        const char key = input.front();
        input.erase(input.begin());
        return key;
    }
    MockView* wakeView = nullptr;
    void waitPress() override {
        assert(wakeView && wakeView->message == "Vault locked");
        assert(GlobalState::getInstance().getLoadedVaultPath().empty());
        wakeView = nullptr;
    }
};

static const std::string sample = "BbZzCcMm%5@#\"?";

static std::string checkKeys() {
    auto scan = std::make_unique<Scan>();
    auto& reader = *scan;
    M5Cardputer.Keyboard.begin(std::move(scan));
    inputs::CardputerInput input;
    const Point2D_t shift{1,2};
    auto poll = [&](std::vector<Point2D_t> keys) {
        reader.set(std::move(keys));
        return input.handler();
    };
    std::set<char> seen;
    // Exercise every unshifted and shifted printable key in both scan orders.
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 14; ++col) {
            const Point2D_t pos{col,row};
            if ((row == 0 && col == 13) || (row == 1 && col == 0) ||
                (row == 2 && (col <= 1 || col == 13)) || (row == 3 && col < 3)) continue;
            const auto key = M5Cardputer.Keyboard.getKeyValue(pos);
            assert(poll({pos}) == key.value_first);
            assert(poll({pos}) == KEY_NONE);
            assert(poll({}) == KEY_NONE);
            assert(poll({pos,shift}) == key.value_second);
            assert(poll({pos}) == KEY_NONE);
            assert(poll({}) == KEY_NONE);
            assert(poll({shift,pos}) == key.value_second);
            assert(poll({shift}) == KEY_NONE);
            assert(poll({}) == KEY_NONE);
            seen.insert(key.value_first);
            seen.insert(key.value_second);
        }
    }
    for (int c = 32; c <= 126; ++c) assert(seen.count(c));
    assert(poll({{7,3},shift}) == 'B');
    assert(poll({{5,0},shift}) == '%'); // swap key while still holding Shift
    assert(poll({{2,0},shift}) == '@');
    assert(poll({{12,3},shift}) == '?');
    assert(poll({{13,0}}) == KEY_DEL);
    assert(poll({{13,2}}) == KEY_OK);
    assert(poll({{13,2}}) == KEY_NONE);
    assert(poll({}) == KEY_NONE);
    const Point2D_t fn{0,2}, left{10,3}, right{12,3};
    auto edit = [&](std::vector<Point2D_t> keys) {
        reader.set(std::move(keys));
        return input.editKey();
    };
    fakeMillis = UINT32_MAX - 240;
    assert(edit({fn}) == KEY_NONE);
    assert(edit({left,fn}) == KEY_CARET_LEFT);
    fakeMillis += 399;
    assert(edit({fn,left}) == KEY_NONE);
    ++fakeMillis;
    assert(edit({fn,left}) == KEY_CARET_LEFT);
    fakeMillis += 84;
    assert(edit({fn,left}) == KEY_NONE);
    ++fakeMillis;
    assert(edit({fn,left}) == KEY_CARET_LEFT);
    assert(edit({left}) == KEY_NONE);
    fakeMillis += 500;
    assert(edit({left}) == KEY_NONE);
    assert(edit({}) == KEY_NONE);
    assert(edit({fn,right}) == KEY_CARET_RIGHT);
    assert(edit({fn,left}) == KEY_CARET_LEFT);
    assert(edit({fn}) == KEY_NONE);
    assert(edit({fn,shift,right}) == KEY_CARET_RIGHT);
    assert(edit({}) == KEY_NONE);
    assert(edit({left}) == ',' && edit({right}) == '/');
    assert(edit({left,shift}) == '<' && edit({right,shift}) == '?');
    assert(edit({}) == KEY_NONE);
    assert(poll({fn,left}) == KEY_ARROW_LEFT);
    assert(poll({fn,right}) == KEY_ARROW_RIGHT);
    assert(poll({}) == KEY_NONE);
    std::cout << "PASS  Fn arrows, both scan orders, repeat and clock wrap, punctuation, menu navigation\n";
    // Reproduce the reported sample from physical positions, independently
    // of the USB test constant. Alternate the order of the modifier.
    std::string typed;
    auto enter = [&](int x, int y, bool shifted) {
        const Point2D_t pos{x,y};
        if (!shifted) typed += poll({pos});
        else if (typed.size() % 4) typed += poll({shift,pos});
        else typed += poll({pos,shift});
        assert(poll({}) == KEY_NONE);
    };
    for (int x : {7,3,5,9}) {
        enter(x,3,true);
        enter(x,3,false);
    }
    enter(5,0,true); enter(5,0,false); enter(2,0,true);
    enter(3,0,true); enter(12,2,true); enter(12,3,true);
    assert(typed == sample);
    std::cout << "PASS  95 printable Cardputer characters, modifier ordering, swaps and releases\n";
    return typed;
}

using Result = UsbService::Result;
static void checkReport(size_t n, unsigned code, unsigned mods) {
    const auto& r = reports.at(n);
    assert(!r.reserved && r.modifier == mods && r.keycode[0] == code);
    for (int j=1; j<6; ++j) assert(!r.keycode[j]);
}
static void checkUsb(UsbService& usb) {
    assert(usb.sendString("a") == Result::NotReady && reports.empty());
    USB.startOK = false;
    assert(!usb.begin());
    USB.startOK = true;
    assert(usb.begin() && usb.begin() && USB.starts == 2);
    assert(usb.sendString("a") == Result::NotReady && reports.empty());
    USB.mounted = true;
    assert(usb.sendString("a") == Result::NotReady);
    endpoint = true;
    assert(usb.isReady() && reports.empty());
    assert(usb.sendString("") == Result::Empty);
    for (const auto& bad : std::vector<std::string>{"x\n", "x\r","x\t","x\x7f","x\xc3\xa9",std::string("x\0",2)}) {
        assert(usb.sendString(bad) == Result::Unsupported);
    }
    usb.setLayout(KeyboardLayout_de_DE);
    assert(usb.sendString("x^") == Result::Unsupported && reports.empty());
    assert(usb.sendString("@") == Result::Sent);
    checkReport(1,0x14,0x40);
    reports.clear();
    // Reference US keyboard, indexed by HID usage starting at A (0x04).
    const std::string lower = "abcdefghijklmnopqrstuvwxyz1234567890     -=[]\\ ;'`,./";
    const std::string upper = "ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()     _+{}| :\"~<>?";
    usb.setLayout(KeyboardLayout_en_US);
    std::string ascii;
    for (int n=32; n<=126; ++n) ascii += static_cast<char>(n);
    assert(usb.sendString(ascii) == Result::Sent && reports.size() == 191);
    checkReport(0,0,0);
    for (size_t i=0; i<ascii.size(); ++i) {
        const char c = ascii[i];
        const bool shifted = lower.find(c) == std::string::npos;
        const auto usage = c == ' ' ? 0x2c : 4+(shifted ? upper : lower).find(c);
        checkReport(2*i+1, usage, shifted ? 2 : 0);
        checkReport(2*i+2, 0, 0);
    }
    reports.clear();
    usb.setLayout(KeyboardLayout_en_UK);
    assert(usb.sendString("@\"#|") == Result::Sent);
    checkReport(1,0x34,2); checkReport(3,0x1f,2);
    checkReport(5,0x31,0); checkReport(7,0x64,2);
    reports.clear();
    usb.setLayout(KeyboardLayout_pt_BR);
    assert(usb.sendString("%^&?/~`|") == Result::Sent && reports.size()==23);
    checkReport(1,0x22,2); checkReport(3,0x34,2); checkReport(5,0x2c,0);
    checkReport(7,0x24,2); checkReport(9,0x87,2); checkReport(11,0x87,0);
    checkReport(13,0x34,0); checkReport(15,0x2c,0);
    checkReport(17,0x2f,2); checkReport(19,0x2c,0); checkReport(21,0x64,2);
    for (const auto& pair : KeyboardLayoutMapper::layoutMap) {
        reports.clear();
        usb.setLayout(pair.second);
        assert(usb.sendString("B%5@#") == Result::Sent && reports.size() == 11);
        for (size_t i=0; i<reports.size(); i+=2) checkReport(i,0,0);
    }
    std::cout << "PASS  US printable HID mapping, UK/DE/BR cases, all 11 layouts, unsupported input\n";
    usb.setLayout(KeyboardLayout_en_US);
    for (failAt=1; failAt<=3; ++failAt) {
        reports.clear();
        assert(usb.sendString("aa") == Result::Interrupted);
        assert(reports.size() == (failAt==1 ? 1 : 4));
        checkReport(reports.size()-1,0,0);
    }
    failAt=0;
    reports.clear();
    resetAt=2;
    assert(usb.sendString("abc") == Result::Interrupted);
    assert(reports.size()==4);
    checkReport(3,0,0);
    resetAt=0;
    reports.clear();
    USB.mounted=false;
    assert(usb.sendString("abc") == Result::NotReady);
    USB.mounted=true;
    assert(reports.empty());
    assert(usb.sendString("aa") == Result::Sent && reports.size()==5);
    checkReport(2,0,0); checkReport(4,0,0);
    reports.clear();
    std::cout << "PASS  USB startup, no host, failed down/up, replug, no automatic replay\n";
}

static void checkProbe() {
    struct ProbeInput : IInput {
        MockView view;
        unsigned step = 0;
        void waitPress() override { assert(false); }
        char handler() override {
            assert(reports.empty() && !USB.disconnects && !USB.connects);
            if (step < 2) {
                assert(view.message == "Plug in, then OK" && USB.starts == 0);
                return step++ == 0 ? KEY_NONE : KEY_OK;
            }
            assert(USB.starts == 1);
            if (!USB.startOK) {
                assert(view.message == "USB start failed");
                return KEY_OK;
            }
            switch (step++) {
                case 2: assert(view.message == "No USB setup"); USB.setupSeen = true; break;
                case 3: assert(view.message == "Setup pending"); USB.attach(); break;
                case 4: assert(view.message == "HID busy"); endpoint = true; break;
                case 5: assert(view.message == "USB ready"); USB.suspended = true; break;
                case 6: assert(view.message == "USB paused"); return KEY_OK;
                default: assert(false);
            }
            return KEY_NONE;
        }
    };
    for (bool ok : {false, true}) {
        USB = {};
        USB.startOK = ok;
        UsbService usb;
        ProbeInput keys;
        UsbProbe::run(usb, keys, keys.view);
        assert(USB.starts == 1 && reports.empty());
    }
    endpoint = false;
    USB = {};
    std::cout << "PASS  manual USB startup, live bus states, start failure and no typing\n";
}

static void checkAttachOrders() {
    using Link = UsbService::Link;
    endpoint = true;
    for (bool pluggedIn : {true, false}) {
        USB = {};
        USB.attachOnStart = pluggedIn;
        UsbService usb;
        assert(usb.begin() && usb.isReady() == pluggedIn);
        if (!pluggedIn) USB.attach();
        assert(usb.isReady() && reports.empty());
        assert(usb.sendString("B%") == Result::Sent && reports.size() == 5);
        reports.clear();
        USB.detach();
        assert(usb.sendString("B%") == Result::NotReady);
        USB.attach();
        assert(usb.isReady() && reports.empty() && USB.starts == 1);
        USB.suspended = true;
        assert(usb.sendString("B%") == Result::NotReady);
        assert(usb.retryConnection() == Link::Suspended);
        USB.suspended = false;
        endpoint = false;
        assert(usb.retryConnection() == Link::Busy);
        endpoint = true;
        USB.detach();
        onDelay = [](unsigned long ms) { assert(ms == 20); USB.attach(); };
        assert(usb.retryConnection() == Link::Ready);
        onDelay = nullptr;
        assert(!USB.disconnects && !USB.connects && reports.empty());
        USB.detach();
        USB.disconnectOK = false;
        assert(usb.retryConnection() == Link::Failed && !USB.connects);
        USB.disconnectOK = true;
        USB.connectOK = false;
        assert(usb.retryConnection() == Link::Failed && USB.connects == 1);
        assert(USB.disconnects == 2 && reports.empty());
    }
    endpoint = false;
    USB = {};
    std::cout << "PASS  USB at startup, late attach, replug, suspended, busy and failed recovery\n";
}

static void checkLine() {
    for (size_t n=0; n<=128; ++n) {
        std::string text;
        for (size_t i=0; i<n; ++i) text += char('a' + i%26);
        LineEditor editor(text);
        for (size_t step=0; step<=2*n; ++step) {
            const size_t pos = step <= n ? n-step : step-n;
            assert(editor.position() == pos && editor.text() == text);
            const auto w = editor.window();
            assert(w.count == std::min(n, w.width) && w.column <= w.count && w.column <= pos);
            const size_t start = pos - w.column;
            assert(std::string(w.cells, w.count) == text.substr(start, w.count));
            assert(w.left == (start>0) && w.right == (start+w.count<n));
            LineEditor inserted = editor;
            assert(inserted.edit('%',128) == (n<128));
            if (n<128) {
                assert(inserted.text() == text.substr(0,pos) + '%' + text.substr(pos));
                assert(inserted.edit(KEY_DEL,128) && inserted.text() == text);
            }
            LineEditor erased = editor;
            assert(erased.edit(KEY_DEL,128) == (pos>0));
            if (pos) assert(erased.text() == text.substr(0,pos-1) + text.substr(pos));
            if (pos==0) assert(!editor.edit(KEY_CARET_LEFT,128));
            if (pos==n) assert(!editor.edit(KEY_CARET_RIGHT,128));
            if (step<2*n) assert(editor.edit(step<n ? KEY_CARET_LEFT : KEY_CARET_RIGHT,128));
        }
    }
    LineEditor imported("a\xc3\xa9z");
    assert(imported.edit(KEY_CARET_LEFT,128) && imported.edit(KEY_DEL,128));
    assert(imported.text()=="az" && imported.position()==1);
    std::cout << "PASS  every caret position and window for 0-128 bytes, bounds, insert, delete and UTF-8 boundaries\n";
}

static void checkUi(UsbService& usb, const std::string& typed) {
    MockView view;
    Sequence input;
    InactivityManager timer(view);
    VerticalSelector vertical(view,input,timer);
    HorizontalSelector horizontal(view,input,timer);
    StringPromptSelector prompt(view,input);
    FieldActionSelector actions(view,input,timer);
    FieldEditorSelector fields(view,input);
    ConfirmationSelector confirm(view,input);
    NvsService nvs;
    LedService leds;
    SdService sd;
    TimeTransformer time;
    UtilityController utility(view,input,horizontal,vertical,fields,prompt,confirm,usb,leds,nvs,sd,time);
    auto& state = GlobalState::getInstance();

    const char L = KEY_CARET_LEFT, R = KEY_CARET_RIGHT;
    input.input = std::string("ac") + L + 'b' + KEY_OK;
    assert(prompt.select("Add","Name","",true,false,true)=="abc" && view.caret==2);
    input.input = std::string("abde") + L + L + 'c' + R + KEY_DEL + 'D' + KEY_OK;
    assert(prompt.select("Edit","Password","",false,true)=="abcDe" && view.caret==4);
    input.input = std::string(1,L) + ",/%?<>\n";
    assert(prompt.select("Edit","Symbols","AB",false,true)=="A,/%?<>B");
    input.input = std::string(1,L) + KEY_DEL + KEY_OK;
    assert(prompt.select("Edit","Suggested","abcde",false,true,false,3,true)=="abce");
    input.input = "\bxyz\n";
    assert(prompt.select("Edit","Suggested","abcde",false,true,false,3,true)=="xyz");
    input.input = std::string(1,L) + KEY_DEL + "ab\nc\n";
    assert(prompt.select("New","Name")=="abc" && input.input.empty());
    input.input = std::string(24,'s') + L + 'W' + KEY_DEL + 'X' + KEY_OK;
    assert(prompt.select("Add","Name","",true,false,true)==std::string(22,'s')+"Xs");
    input.input = std::string("ac") + L + 'b' + KEY_OK;
    assert(vertical.select("Search",{"ac","abc","bc"},true,true)==1 && view.caret==2);
    input.input = std::string("ab.") + L + KEY_OK;
    assert(vertical.select("Search",{"abc","abd"},true,true)==1);
    input.input = std::string("ac") + L + KEY_ESC_CUSTOM;
    assert(prompt.select("Cancel","Name","",true,false,true).empty() && reports.empty());
    std::cout << "PASS  prompts, suggestions, limits, cancellation, search and selection preservation\n";

    EntryRepository duplicateRepo;
    EntryService duplicateService(duplicateRepo);
    CryptoService unused;
    ModelTransformer models;
    EntryController controller(view,input,horizontal,vertical,actions,confirm,prompt,
        duplicateService,unused,usb,leds,nvs,models);
    Entry same("Demo", "User", "ac1", "notes");
    duplicateService.addEntry(same);
    duplicateService.addEntry(same);
    size_t row = std::string::npos;
    input.input = "de\n";
    auto selected = controller.handleEntrySelection(row);
    assert(row==1);
    Field pass("Pass","ac1");
    input.input = std::string(2,L) + 'b' + KEY_OK;
    view.editorFrames.clear();
    assert(controller.handleEntryUpdate(row,selected,pass));
    assert(view.editorFrames.front() == "ac1" && view.editorFrames.back() == "abc1");
    assert(pass.getValue()=="abc1" && selected.getPassword()=="abc1");
    JsonTransformer roundTrip;
    const auto saved = roundTrip.mergeEntriesAndCategoriesToJson(duplicateService.getAllEntries(),{});
    const auto reopened = roundTrip.fromJsonToEntries(saved);
    assert(reopened.size()==2 && reopened[0].getPassword()=="ac1" && reopened[1].getPassword()=="abc1");
    assert(!duplicateService.updateField(1,same,Field("Pass","bad")) && same.getPassword()=="ac1");
    input.input = "Z\n";
    assert(!controller.handleEntryUpdate(99,selected,pass));
    assert(pass.getValue()=="abc1" && selected.getPassword()=="abc1" && reports.empty());
    std::cout << "PASS  filtered duplicate edit, selected row only, JSON reopen, refused stale changes and no USB typing\n";

    input.input = std::string("..\n") + std::string(3,L) + "u\n,";
    utility.handleGeneralSettings();
    assert(view.message == "Correct!" && view.caret == 6 && reports.empty());
    view.message.clear();
    input.input = std::string("..\n") + KEY_ESC_CUSTOM + ',';
    utility.handleGeneralSettings();
    assert(view.message.empty() && reports.empty());
    std::cout << "PASS  local editor practice and cancel with no USB reports\n";

    const std::string dummy = "B%5@#%%s%02d\"\\<>?~!*()+,.`";
    input.input = dummy + KEY_OK;
    assert(prompt.select("Test","Dummy","",false,true)==dummy);
    JsonTransformer json;
    const auto serialized = json.mergeEntriesAndCategoriesToJson({Entry("Demo","User",dummy,dummy)},{});
    const auto restored = json.fromJsonToEntries(serialized);
    assert(restored.size()==1 && restored[0].getPassword()==dummy && restored[0].getNotes()==dummy);
    input.input = "x\n.;;\b.\n";
    assert(vertical.select("Items", {"aa","bb"}, true,true)==1);
    input.input = "d.\n";
    assert(vertical.select("Items", {"other","demo","demo"},true,true)==2);
    input.input = ".;\n,";
    assert(vertical.select("Empty", {})==-1);
    input.input = ".\n";
    assert(vertical.select("Fields", {"same","same"})==1);
    input.input = "m";
    assert(actions.select("Pass",dummy) == ActionEnum::UpdateField && reports.empty());
    input.input = "\n";
    assert(actions.select("Pass",dummy) == ActionEnum::SendToUsb && reports.empty());
    EntryRepository repo;
    EntryService entries(repo);
    entries.addEntry(Entry("Demo","Tester","A",""));
    entries.addEntry(Entry("Demo","Tester","B",""));
    assert(!entries.deleteEntryAt(2) && entries.deleteEntryAt(0));
    assert(repo.getAllEntries().size()==1 && repo.getAllEntries()[0].getPassword()=="B");
    std::cout << "PASS  text and JSON round trip, search, duplicate rows, empty selection and field actions\n";

    view.editorFrames.clear();
    input.input = std::string("acde") + L + L + L + "b\n";
    assert(prompt.secret("Test", "Synthetic") == "abcde");
    assert(view.editorFrames.back() == "*****");
    for (const auto& frame : view.editorFrames) assert(frame.find_first_not_of('*') == std::string::npos);
    view.displayedValues.clear();
    input.input = "\n";
    assert(actions.select("Pass",dummy) == ActionEnum::SendToUsb);
    assert(view.displayedValues.size()==1 && view.displayedValues[0] != dummy);
    const auto covered = view.displayedValues.front();
    view.displayedValues.clear();
    input.input = "vv,";
    assert(actions.select("Pass",dummy) == ActionEnum::None);
    assert(view.displayedValues == std::vector<std::string>({covered,dummy,covered}));
    view.displayedValues.clear();
    fakeMillis = UINT32_MAX - 3200;
    input.tick = 2500;
    input.input = std::string("v") + KEY_NONE + KEY_NONE + 'v' + 'm';
    assert(actions.select("Pass",dummy) == ActionEnum::UpdateField);
    assert(view.displayedValues == std::vector<std::string>({covered,dummy,covered,dummy,covered}));
    input.tick = 0;
    assert(reports.empty());
    std::cout << "PASS  secret editor masking, explicit reveal, hide on exit, five-second timeout across timer wrap\n";

    const auto maskMenu = std::string(6, '.') + KEY_OK;
    // The picker starts at the current choice. Select each mode from 5s.
    size_t defaultIndex = 0;
    const size_t modes = sizeof(passwordMasks)/sizeof(passwordMasks[0]);
    while (defaultIndex < modes && passwordMasks[defaultIndex].seconds != 5) ++defaultIndex;
    assert(defaultIndex < modes);
    for (size_t i=0; i<modes; ++i) {
        const auto& mode = passwordMasks[i];
        state.setPasswordMask("5");
        const auto pick = maskMenu + std::string((i + modes - defaultIndex) % modes,'/') + KEY_OK;
        if (!mode.hideSaved()) {
            input.input = pick + KEY_ESC_CUSTOM + ',';
            utility.handleGeneralSettings();
            assert(input.input.empty() && state.getPasswordMask().seconds == 5);
        }
        input.input = pick + (mode.hideSaved() ? "" : "\n") + ',';
        utility.handleGeneralSettings();
        assert(input.input.empty() && state.getPasswordMask().id == std::string(mode.id));
        assert(nvs.getString(PasswordMask::key) == mode.id || i == defaultIndex);
        state.setPasswordMask("invalid");
        utility.handleLoadNvs();
        assert(state.getPasswordMask().id == std::string(mode.id));

        input.input = "p";
        const auto chosen = controller.handleFieldSelection(selected);
        assert(chosen.getValue() == "abc1");
        assert(view.displayedOptions.at(1) == (mode.hideSaved() ? "********" : "abc1"));

        view.displayedValues.clear();
        if (mode.hideSaved()) {
            fakeMillis = UINT32_MAX - mode.seconds * 750;
            input.tick = mode.seconds * 500;
            input.input = std::string("v") + KEY_NONE + KEY_NONE + 'v' + ',';
            assert(actions.select("Pass",dummy)==ActionEnum::None);
            const std::string hint = "v to show (" + std::to_string(mode.seconds) + "s)";
            assert(view.displayedValues == std::vector<std::string>({hint,dummy,hint,dummy,hint}));
            // A second V one tick before expiry must still hide the visible value.
            view.displayedValues.clear();
            input.tick = mode.seconds * 1000 - 1;
            input.input = std::string("v") + KEY_NONE + 'v' + ',';
            assert(actions.select("Pass",dummy)==ActionEnum::None);
            assert(view.displayedValues == std::vector<std::string>({hint,dummy,hint}));
        } else {
            input.tick = 90000;
            input.input = std::string("v") + KEY_NONE + ',';
            assert(actions.select("Pass",dummy)==ActionEnum::None);
            assert(view.displayedValues == std::vector<std::string>({dummy}));
        }
        input.tick = 0;
        input.input = "demo\n";
        view.editorFrames.clear();
        assert(prompt.secret("Test","Master") == "demo");
        assert(view.editorFrames.back() == (mode.hideMaster ? "****" : "demo"));
        input.input = std::string(1,KEY_OK);
        view.editorFrames.clear();
        assert(prompt.accountPassword("Demo", dummy,true) == dummy);
        assert(view.editorFrames == std::vector<std::string>({dummy}));
        assert(reports.empty());
        nvs.remove(PasswordMask::key);
    }
    nvs.saveString(PasswordMask::key, "bad");
    utility.handleLoadNvs();
    assert(state.getPasswordMask().seconds == 5 && state.getPasswordMask().hideMaster);
    input.input = maskMenu + '/' + KEY_ESC_CUSTOM + ',';
    utility.handleGeneralSettings();
    assert(nvs.getString(PasswordMask::key) == "bad" && input.input.empty());
    Preferences::failWrites = true;
    input.input = maskMenu + "/\n,";
    utility.handleGeneralSettings();
    Preferences::failWrites = false;
    assert(state.getPasswordMask().seconds==5 && view.message=="Setting not saved");
    nvs.remove(PasswordMask::key);
    std::cout << "PASS  eight reveal timers, both Off modes, menu preview, persistence, cancellation and failed writes\n";

    for (size_t n = 0; n <= 128; ++n) {
        const std::string text(n,'W');
        assert(LineEditor::fitsPasswordGrid(text));
        for (size_t cursor=0; cursor<=n; ++cursor) {
            const PasswordLayout layout(n,cursor,true);
            const auto caret = layout.position(cursor);
            const int cx = caret.x + (cursor < n ? -3 : 1);
            assert(cx>=16 && cx+2<=224 && caret.y>=57 && caret.y+layout.glyphHeight<=95);
            for (size_t j=0; j<n; ++j) {
                const auto cell = layout.position(j);
                const int w = layout.columns == 20 ? 9 : 6;
                assert(cell.x>=16 && cell.x+w<=224 && cell.y>=57 && cell.y+layout.glyphHeight<=95);
                assert(cell.y!=caret.y || cell.x>=cx+2 || cell.x+w<=cx);
            }
        }
    }
    assert(!LineEditor::fitsPasswordGrid(std::string(129,'W')));
    input.input = std::string(97,L) + KEY_DEL + 'Z' + KEY_OK;
    view.editorFrames.clear();
    auto changed = prompt.accountPassword("Edit",std::string(128,'W'));
    assert(changed.size()==128 && changed[30]=='Z' && view.editorFrames.back()==changed);
    std::cout << "PASS  full password display and non-overlapping caret at every position through 128 printable characters\n";

    const auto brightness = state.getSelectedScreenBrightness();
    nvs.saveString(state.getNvsScreenBrightness(), "invalid");
    utility.handleLoadNvs();
    assert(brightness == state.getSelectedScreenBrightness());
    for (int i=3; i<=5; ++i) {
        input.input = std::string(i, '.') + KEY_OK + '/' + KEY_ESC_CUSTOM + ',';
        utility.handleGeneralSettings();
        assert(input.input.empty() && nvs.getString(state.getNvsScreenBrightness()) == "invalid");
        assert(nvs.getString(state.getNvsInactivityScreenTimeout()).empty());
        assert(nvs.getString(state.getNvsInactivityLockTimeout()).empty());
    }
    nvs.remove(state.getNvsScreenBrightness());
    std::cout << "PASS  cancelled settings leave preferences unchanged, invalid saved brightness ignored\n";

    const auto timeout = state.getInactivityLockTimeout();
    state.setInactivityLockTimeout(0);
    input.input = KEY_OK;
    assert(prompt.select("Edit", "Demo", dummy, false, true).empty());
    assert(state.getVaultIsLocked() && input.input.size() == 1);
    timer.reset();
    assert(state.getVaultIsLocked() && !utility.handleUsbTyping(dummy));
    assert(actions.select("Pass",dummy) == ActionEnum::None);
    assert(horizontal.select("Locked", {"x"}) == -1 && vertical.select("Locked", {"x"}) == -1);
    assert(input.input.size() == 1 && reports.empty());
    state.setVaultIsLocked(false); // simulate completed wake
    timer.reset();
    assert(!confirm.select("Confirm", "Demo"));
    assert(state.getVaultIsLocked() && input.input.size() == 1 && reports.empty());
    state.setVaultIsLocked(false);
    timer.reset();
    state.setInactivityLockTimeout(timeout);
    input.input.clear();
    std::cout << "PASS  expired text and confirmation prompts reject pending OK before input\n";

    CategoryRepository catRepo;
    CategoryService categories(catRepo);
    VaultSession session(entries, categories);
    for (bool lock : {false, true}) {
        state.setSelectedKeyboardLayout("English (UK)");
        state.setLoadedVaultPath("/dummy.vault");
        state.setLoadedVaultPassword("dummy");
        state.setLastUsedUsername("test-user");
        std::string name = "demo";
        entries.setContainerName(name);
        entries.addEntry(Entry("demo", "test-user", dummy, ""));
        categories.addCategory(Category(1, "test category"));
        session.selectedEntry = entries.getAllEntries().back();
        session.selectedField = Field("Pass", dummy);
        if (lock) timer.lockVault();
        const bool wasOpen = session.reset();
        assert(wasOpen && state.getLoadedVaultPath().empty());
        assert(state.getLoadedVaultPassword().empty() && state.getLastUsedUsername().empty());
        assert(session.selectedEntry.empty() && session.selectedField.empty());
        assert(entries.getVaultName().empty() && entries.getAllEntries().empty());
        assert(categories.getAllCategories().empty() && reports.empty());
        assert(state.getSelectedKeyboardLayout() == "English (UK)");
        if (lock) {
            assert(state.getVaultIsLocked());
            input.wakeView = &view;
            utility.handleInactivity(wasOpen);
            assert(!input.wakeView && !state.getVaultIsLocked() && reports.empty());
            timer.reset();
        }
        assert(!session.reset());
        entries.addEntry(Entry("new", "new-user", "new-value", ""));
        assert(entries.getAllEntries().size() == 1 && entries.getAllEntries()[0].getServiceName()=="new");
    }
    std::cout << "PASS  vault reset, fresh entries, cleared selections and locked screen before wake\n";

    nvs.saveString(state.getNvsKeyboardLayout(),"English (UK)");
    utility.handleLoadNvs();
    assert(utility.handleKeyboardInitialization() && reports.empty());
    assert(utility.handleUsbTyping("@"));
    checkReport(1,0x34,2);
    reports.clear();
    // Open the keyboard setting, rotate UK to US, then exit settings.
    input.input = "\n/\n,";
    utility.handleGeneralSettings();
    assert(state.getSelectedKeyboardLayout()=="English (US)");
    assert(nvs.getString(state.getNvsKeyboardLayout())=="English (US)");
    assert(utility.handleUsbTyping("@"));
    checkReport(1,0x1f,2);
    reports.clear();
    input.input = typed + KEY_OK;
    auto value = prompt.select("Test","Dummy","",false,true);
    auto entriesFromJson = json.fromJsonToEntries(
        json.mergeEntriesAndCategoriesToJson({Entry("Demo","User",value,"")},{}));
    assert(entriesFromJson.size()==1 && entriesFromJson[0].getPassword()==sample);
    assert(utility.handleUsbTyping(entriesFromJson[0].getPassword()));
    const unsigned codes[] = {5,5,29,29,6,6,16,16,34,34,31,32,52,56};
    assert(reports.size()==29);
    checkReport(0,0,0);
    for (size_t i=0; i<sample.size(); ++i) {
        checkReport(2*i+1,codes[i],i>=10 || i%2==0 ? 2 : 0);
        checkReport(2*i+2,0,0);
    }
    reports.clear();
    std::cout << "PASS  14/14 simulated keys through editor, JSON and US HID reports\n";
    // Select USB test. Cancel once and then confirm once.
    input.input = ".\n,,";
    utility.handleGeneralSettings();
    assert(reports.empty());
    input.input = ".\n\n,";
    utility.handleGeneralSettings();
    assert(reports.size()==29);
    checkReport(1,0x05,2); checkReport(17,0x22,2); checkReport(21,0x1f,2);
    checkReport(27,0x38,2); checkReport(28,0,0);
    reports.clear();
    USB.mounted = false;
    assert(!utility.handleUsbTyping("abc") && reports.empty());
    assert(view.message == "USB host not ready");
    assert(USB.disconnects == 1 && USB.connects == 1);
    USB.attachOnRetry = true;
    input.input = ".\n\n,";
    utility.handleGeneralSettings();
    assert(view.message == "USB ready - retry" && reports.empty());
    assert(USB.disconnects == 2 && USB.connects == 2);
    input.input = ".\n\n,";
    utility.handleGeneralSettings();
    assert(reports.size() == 29 && USB.disconnects == 2);
    reports.clear();
    USB.detach();
    assert(!utility.handleUsbTyping("abc") && usb.isReady() && reports.empty());
    assert(utility.handleUsbTyping("Z") && reports.size() == 3);
    checkReport(1,0x1d,2);
    reports.clear();
    std::cout << "PASS  one reconnect per failed request, no field or sample replay\n";
    nvs.clearNamespace();
    utility.handleLoadNvs();
    input.input = KEY_ESC_CUSTOM;
    assert(!utility.handleKeyboardInitialization());
    assert(state.getSelectedKeyboardLayout().empty() && reports.empty());
    std::cout << "PASS  saved layout, live switch, sample confirmation, cancel and offline send\n";
}

static void checkVaultDocuments() {
    JsonTransformer parser;
    std::vector<Entry> entries = {Entry("original", "temp", "fixture", "")};
    std::vector<Category> groups = {Category(7,"old")};
    const std::string minimal = R"({"serviceName":"local","username":"demo","password":"ab%"})";
    const auto valid = std::string("{\"entries\":[") + minimal + "],\"categories\":[]}";
    for (size_t n=0; n<valid.size(); ++n) {
        assert(!parser.parseVault(valid.substr(0,n),entries,groups));
        assert(entries.size()==1 && groups.size()==1);
    }
    const std::vector<std::string> invalid = {
        "{}", valid+"{}", valid+"!", R"({"entries":{},"categories":[]})",
        R"({"entries":[],"categories":[null]})", R"({"entries":[null],"categories":[]})",
        R"({"entries":[{"username":"u","password":false,"serviceName":"x"}],"categories":[]})",
        R"({"entries":[{"username":"u","password":"p\u0000b","serviceName":"x"}],"categories":[]})",
        R"({"entries":[{"username":"u","password":"p","serviceName":"x","notes":[{}]}],"categories":[]})",
        "{\"entries\":[" + minimal + "],\"categories\":[{\"name\":false,\"index\":0}]}",
        "{\"entries\":[" + minimal + ",{}],\"categories\":[]}"
    };
    for (const auto& doc : invalid) {
        assert(!parser.parseVault(doc,entries,groups));
        assert(entries.size()==1 && entries[0].getServiceName()=="original");
        assert(groups.size()==1 && groups[0].getIndex()==7);
    }
    assert(parser.parseVault(valid+"\r\n",entries,groups));
    assert(groups.empty() && entries.size()==1 && entries[0].getNotes().empty());
    assert(entries[0].getPassword()=="ab%" && entries[0].getLink().empty());
    const auto maximum = GlobalState::getInstance().getMaxSavedPasswordCount();
    std::vector<Entry> many(maximum,Entry("Demo","User",std::string(128,'%'),"note"));
    many[0].setUpdatedAt(12345);
    auto big = parser.mergeEntriesAndCategoriesToJson(many,{Category(4,"group")});
    assert(parser.parseVault(big,entries,groups) && entries.size()==maximum);
    assert(entries[0].getUpdatedAt()==12345);
    assert(entries.back().getPassword()==std::string(128,'%') && groups.at(0).getName()=="group");
    assert(parser.parseVault(parser.emptyJsonStructure(),entries,groups));
    assert(entries.empty() && groups.empty());
    std::cout << "PASS  transactional vault parsing, every truncated prefix, invalid rows, missing optional fields, 100 entries on host\n";
}

void checkStorage();

int main() {
    checkLine();
    checkProbe();
    checkAttachOrders();
    UsbService usb;
    const auto typed = checkKeys();
    checkUsb(usb);
    checkUi(usb, typed);
    checkVaultDocuments();
    checkStorage();
}
