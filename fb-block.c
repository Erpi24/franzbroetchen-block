#include <ApplicationServices/ApplicationServices.h>
#include <Carbon/Carbon.h>
#include <os/log.h>
#include <stdbool.h>

static const UniChar trigger[] = {'f', 'r', 'a', 'n', 'z', 'b'};
static size_t matched;
static CGEventTimestamp last_key;
static CFMachPortRef keyboard_tap;

static bool check_character(UniChar character) {
    const size_t trigger_length = sizeof(trigger) / sizeof(trigger[0]);

    if (character >= 'A' && character <= 'Z') {
        character += 'a' - 'A';
    }

    // The initial 'f' occurs only once in the trigger.
    if (character != trigger[matched]) {
        matched = character == trigger[0] ? 1 : 0;
        return false;
    }
    if (++matched == trigger_length) {
        matched = 0;
        return true;
    }
    return false;
}

static void lock_screen(void) {
    CGEventRef down = CGEventCreateKeyboardEvent(NULL, kVK_ANSI_Q, true);
    CGEventRef up = CGEventCreateKeyboardEvent(NULL, kVK_ANSI_Q, false);
    if (down && up) {
        CGEventSetFlags(down, kCGEventFlagMaskControl | kCGEventFlagMaskCommand);
        CGEventSetFlags(up, kCGEventFlagMaskControl | kCGEventFlagMaskCommand);
        CGEventPost(kCGHIDEventTap, down);
        CGEventPost(kCGHIDEventTap, up);
    }
    if (down) CFRelease(down);
    if (up) CFRelease(up);
}

static CGEventRef handle_event(CGEventTapProxy proxy, CGEventType type,
                               CGEventRef event, void *context) {
    (void)proxy;
    (void)context;

    if (type == kCGEventTapDisabledByTimeout || type == kCGEventTapDisabledByUserInput) {
        matched = 0;
        CGEventTapEnable(keyboard_tap, true);
        return event;
    }
    if (type != kCGEventKeyDown ||
        (CGEventGetFlags(event) & (kCGEventFlagMaskCommand | kCGEventFlagMaskControl))) {
        matched = 0;
        return event;
    }

    CGEventTimestamp timestamp = CGEventGetTimestamp(event);
    if (timestamp - last_key > 4000000000ULL) matched = 0;
    last_key = timestamp;

    UniChar character;
    UniCharCount length = 0;
    CGEventKeyboardGetUnicodeString(event, 1, &length, &character);
    if (length != 1) {
        matched = 0;
    } else if (check_character(character)) {
        lock_screen();
    }
    return event;
}

static void start_when_authorized(CFRunLoopTimerRef timer, void *context) {
    (void)context;
    static bool asked_listen;
    static bool asked_post;

    if (!CGPreflightListenEventAccess()) {
        if (!asked_listen) {
            asked_listen = true;
            os_log(OS_LOG_DEFAULT, "FB-Block wartet auf Input-Monitoring");
            CGRequestListenEventAccess();
        }
        return;
    }
    if (!CGPreflightPostEventAccess()) {
        if (!asked_post) {
            asked_post = true;
            os_log(OS_LOG_DEFAULT, "FB-Block wartet auf Bedienungshilfen");
            CGRequestPostEventAccess();
        }
        return;
    }

    CGEventMask mask = CGEventMaskBit(kCGEventKeyDown) |
                       CGEventMaskBit(kCGEventLeftMouseDown) |
                       CGEventMaskBit(kCGEventRightMouseDown) |
                       CGEventMaskBit(kCGEventOtherMouseDown);
    keyboard_tap = CGEventTapCreate(kCGSessionEventTap, kCGHeadInsertEventTap,
                                   kCGEventTapOptionListenOnly, mask, handle_event, NULL);
    if (!keyboard_tap) return;

    CFRunLoopSourceRef source = CFMachPortCreateRunLoopSource(NULL, keyboard_tap, 0);
    if (!source) {
        CFRelease(keyboard_tap);
        keyboard_tap = NULL;
        return;
    }
    CFRunLoopAddSource(CFRunLoopGetCurrent(), source, kCFRunLoopCommonModes);
    CFRelease(source);
    CGEventTapEnable(keyboard_tap, true);
    CFRunLoopTimerInvalidate(timer);
    os_log(OS_LOG_DEFAULT, "FB-Block aktiv");
}

int main(void) {
    CFRunLoopTimerRef timer = CFRunLoopTimerCreate(NULL, CFAbsoluteTimeGetCurrent(),
                                                  3, 0, 0, start_when_authorized, NULL);
    if (!timer) return 1;
    CFRunLoopAddTimer(CFRunLoopGetCurrent(), timer, kCFRunLoopCommonModes);
    CFRelease(timer);
    CFRunLoopRun();
    return 0;
}
