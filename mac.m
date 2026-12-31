// Lo que solo AppKit sabe: elegir un archivo, abrir un enlace y recibir documentos soltados o abiertos desde el Finder.
// Todo se llama desde el hilo de la ventana.
#import <AppKit/AppKit.h>
#import <QuartzCore/QuartzCore.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import <objc/runtime.h>

static NSMutableArray<NSString *> *waiting;
static NSWindow *window;

// Despierta a la ventana, que en reposo no mira si hay algo.
static void wake(void) {
    [NSApp postEvent:[NSEvent otherEventWithType:NSEventTypeApplicationDefined location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:0 context:nil subtype:0 data1:0 data2:0] atStart:NO];
}

static void receive(NSArray<NSString *> *paths) {
    if (!waiting) waiting = [NSMutableArray array];
    [waiting addObjectsFromArray:paths];
    wake();
}

static int32_t copy_out(NSString *path, uint8_t *out, size_t cap) {
    const char *text = path.UTF8String;
    size_t n = text ? strlen(text) : 0;
    if (n == 0 || n > cap) return 0;
    memcpy(out, text, n);
    return (int32_t)n;
}

static NSArray<NSString *> *paths_of(NSArray<NSURL *> *urls) {
    NSMutableArray<NSString *> *paths = [NSMutableArray array];
    for (NSURL *u in urls) if (u.path) [paths addObject:u.path];
    return paths;
}

static NSArray<NSString *> *dropped(id<NSDraggingInfo> info) {
    NSArray<NSURL *> *urls = [info.draggingPasteboard readObjectsForClasses:@[ NSURL.class ] options:@{ NSPasteboardURLReadingFileURLsOnlyKey : @YES }];
    return paths_of(urls);
}

static NSDragOperation drag_enter(id self, SEL cmd, id<NSDraggingInfo> info) { return dropped(info).count ? NSDragOperationCopy : NSDragOperationNone; }
static BOOL drag_drop(id self, SEL cmd, id<NSDraggingInfo> info) {
    NSArray<NSString *> *paths = dropped(info);
    receive(paths);
    return paths.count > 0;
}
static void open_files(id self, SEL cmd, NSApplication *app, NSArray<NSString *> *paths) {
    receive(paths);
    [app replyToOpenOrPrint:NSApplicationDelegateReplySuccess];
}

// Antes de abrir la ventana: el Finder manda el documento nada más arrancar.
void kyorinrin_setup(void) {
    // Blood pone su propio delegado; se le suma el método que le falta.
    Class delegate = NSClassFromString(@"UiAppDelegate");
    if (delegate) class_addMethod(delegate, @selector(application:openFiles:), (IMP)open_files, "v@:@@");
}

// Con la ventana ya abierta: que acepte archivos soltados.
void kyorinrin_ready(void) {
    for (NSWindow *w in NSApp.windows) {
        NSView *view = w.contentView;
        if (!view || !w.isVisible) continue;
        window = w;
        class_addMethod(view.class, @selector(draggingEntered:), (IMP)drag_enter, "Q@:@");
        class_addMethod(view.class, @selector(performDragOperation:), (IMP)drag_drop, "B@:@");
        [view registerForDraggedTypes:@[ NSPasteboardTypeFileURL ]];
    }
}

int32_t kyorinrin_take(uint8_t *out, size_t cap) {
    if (!waiting.count) return 0;
    NSString *path = waiting.firstObject;
    [waiting removeObjectAtIndex:0];
    return copy_out(path, out, cap);
}

// macOS ya manda los documentos a la app abierta (`open_files`).
int32_t kyorinrin_hand_over(const uint8_t *path, size_t len) { (void)path; (void)len; return 0; }

void kyorinrin_pick(int32_t folder) {
    @autoreleasepool {
        NSOpenPanel *panel = [NSOpenPanel openPanel];
        panel.message = @"Elige documentos Markdown o una carpeta";
        panel.allowsMultipleSelection = YES;
        panel.canChooseDirectories = YES;
        panel.prompt = @"Abrir";
        if ([panel runModal] == NSModalResponseOK) receive(paths_of(panel.URLs));
    }
}

// Los archivos copiados en el Finder, si los hay.
int32_t kyorinrin_copied(void) {
    @autoreleasepool {
        NSArray<NSURL *> *urls = [NSPasteboard.generalPasteboard readObjectsForClasses:@[ NSURL.class ] options:@{ NSPasteboardURLReadingFileURLsOnlyKey : @YES }];
        NSArray<NSString *> *paths = paths_of(urls);
        if (paths.count) receive(paths);
        return (int32_t)paths.count;
    }
}

int32_t kyorinrin_open(const uint8_t *url, size_t len) {
    @autoreleasepool {
        NSString *text = [[NSString alloc] initWithBytes:url length:len encoding:NSUTF8StringEncoding];
        NSURL *found = text ? [NSURL URLWithString:text] : nil;
        NSString *scheme = found.scheme.lowercaseString;
        if (![@[ @"http", @"https", @"mailto" ] containsObject:scheme ?: @""]) return 0;
        return [NSWorkspace.sharedWorkspace openURL:found];
    }
}

int32_t kyorinrin_dark(void) { return [[NSUserDefaults.standardUserDefaults stringForKey:@"AppleInterfaceStyle"] isEqualToString:@"Dark"]; }
int32_t kyorinrin_still(void) { return NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion; }
int32_t kyorinrin_full(void) { return (window.styleMask & NSWindowStyleMaskFullScreen) != 0; }

// ---- Guardar

int32_t kyorinrin_name(uint8_t *out, size_t cap) {
    @autoreleasepool {
        NSSavePanel *panel = [NSSavePanel savePanel];
        panel.message = @"Guardar el documento Markdown";
        panel.prompt = @"Guardar";
        panel.nameFieldStringValue = @"Sin título.md";
        UTType *type = [UTType typeWithFilenameExtension:@"md"];
        if (type) panel.allowedContentTypes = @[ type ];
        panel.allowsOtherFileTypes = YES;
        return [panel runModal] == NSModalResponseOK && panel.URL.path ? copy_out(panel.URL.path, out, cap) : 0;
    }
}

int32_t kyorinrin_write(const uint8_t *path, size_t path_len, const uint8_t *bytes, size_t len) {
    @autoreleasepool {
        NSString *name = [[NSString alloc] initWithBytes:path length:path_len encoding:NSUTF8StringEncoding];
        if (!name) return 0;
        NSURL *file = [NSURL fileURLWithPath:name].URLByResolvingSymlinksInPath;
        NSData *data = [NSData dataWithBytes:bytes length:len];
        NSFileManager *files = NSFileManager.defaultManager;
        if (![files fileExistsAtPath:file.path]) return [data writeToURL:file atomically:YES];
        // Aparte y en el mismo disco; luego se cambian de golpe, y el nuevo hereda permisos y etiquetas.
        NSURL *folder = [files URLForDirectory:NSItemReplacementDirectory inDomain:NSUserDomainMask appropriateForURL:file create:YES error:NULL];
        NSURL *fresh = [folder URLByAppendingPathComponent:file.lastPathComponent];
        BOOL ok = fresh && [files isWritableFileAtPath:file.path] && [data writeToURL:fresh atomically:NO] && [files replaceItemAtURL:file withItemAtURL:fresh backupItemName:nil options:0 resultingItemURL:NULL error:NULL];
        if (folder) [files removeItemAtURL:folder error:NULL];
        return ok;
    }
}

int32_t kyorinrin_question(int32_t kind, const uint8_t *name, size_t len) {
    @autoreleasepool {
        NSString *file = [[NSString alloc] initWithBytes:name length:len encoding:NSUTF8StringEncoding] ?: @"";
        NSAlert *alert = [NSAlert new];
        if (kind == 1) {
            alert.messageText = [NSString stringWithFormat:@"«%@» cambió fuera de Kyorinrin", file];
            alert.informativeText = @"Si lo reemplazas, se pierde lo que escribió el otro programa.";
            [alert addButtonWithTitle:@"Cancelar"];
            [alert addButtonWithTitle:@"Reemplazar"].hasDestructiveAction = YES;
            return [alert runModal] == NSAlertSecondButtonReturn ? 1 : 0;
        }
        alert.messageText = [NSString stringWithFormat:@"¿Guardar los cambios de «%@»?", file];
        alert.informativeText = @"Si no los guardas, se pierden.";
        [alert addButtonWithTitle:@"Guardar"];
        [alert addButtonWithTitle:@"Cancelar"].keyEquivalent = @"\033";
        [alert addButtonWithTitle:@"No guardar"].hasDestructiveAction = YES;
        NSModalResponse got = [alert runModal];
        return got == NSAlertFirstButtonReturn ? 1 : got == NSAlertThirdButtonReturn ? 2 : 0;
    }
}

// ---- El editor: el texto del sistema, encima de lo que pinta Blood

static int32_t revision, command;

@interface KyorinrinText : NSTextView
@end
@implementation KyorinrinText
// Soltar un archivo lo abre, igual que en el resto de la ventana.
- (NSArray<NSPasteboardType> *)acceptableDragTypes { return @[ NSPasteboardTypeString ]; }
- (BOOL)performKeyEquivalent:(NSEvent *)e {
    NSEventModifierFlags mods = e.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagOption | NSEventModifierFlagControl | NSEventModifierFlagShift);
    unichar c = e.charactersIgnoringModifiers.length ? [e.charactersIgnoringModifiers.lowercaseString characterAtIndex:0] : 0;
    if (c == '=') c = '+';
    bool ours = mods == NSEventModifierFlagCommand && c && strchr("esnow+-0", c < 128 ? (int)c : 1);
    if (c == '+' && mods == (NSEventModifierFlagCommand | NSEventModifierFlagShift)) ours = true;
    // Ctrl+Tab y Ctrl+Mayús+Tab pasan de un documento abierto a otro.
    if ((c == 9 && mods == NSEventModifierFlagControl) || (c == 25 && mods == (NSEventModifierFlagControl | NSEventModifierFlagShift))) ours = true;
    if (!ours) return [super performKeyEquivalent:e];
    command = c;
    wake();
    return YES;
}
- (void)didChangeText { [super didChangeText]; revision++; wake(); }
@end

@interface KyorinrinPane : NSView
@end
@implementation KyorinrinPane
- (BOOL)isFlipped { return YES; }
@end

static KyorinrinPane *pane;
static NSScrollView *scroller;
static KyorinrinText *text;

static NSColor *rgb(uint32_t c) { return [NSColor colorWithSRGBRed:(c >> 16 & 255) / 255.0 green:(c >> 8 & 255) / 255.0 blue:(c & 255) / 255.0 alpha:1]; }

static void make_editor(void) {
    pane = [[KyorinrinPane alloc] initWithFrame:NSZeroRect];
    pane.wantsLayer = YES;
    pane.layer.masksToBounds = YES;
    scroller = [[NSScrollView alloc] initWithFrame:NSMakeRect(0, 0, 400, 400)];
    scroller.hasVerticalScroller = YES;
    scroller.autohidesScrollers = YES;
    scroller.borderType = NSNoBorder;
    scroller.automaticallyAdjustsContentInsets = NO;
    text = [[KyorinrinText alloc] initWithFrame:scroller.bounds];
    text.minSize = NSZeroSize;
    text.maxSize = NSMakeSize(CGFLOAT_MAX, CGFLOAT_MAX);
    text.verticallyResizable = YES;
    text.autoresizingMask = NSViewWidthSizable;
    text.textContainer.widthTracksTextView = YES;
    text.textContainerInset = NSMakeSize(20, 20);
    text.richText = NO;
    text.importsGraphics = NO;
    text.allowsUndo = YES;
    text.usesFindBar = YES;
    // En Markdown, unas comillas o unos guiones «bonitos» cambian el significado.
    text.automaticQuoteSubstitutionEnabled = NO;
    text.automaticDashSubstitutionEnabled = NO;
    text.automaticTextReplacementEnabled = NO;
    text.automaticSpellingCorrectionEnabled = NO;
    text.automaticLinkDetectionEnabled = NO;
    text.accessibilityLabel = @"Markdown";
    scroller.documentView = text;
    // La hoja acompaña al desplazamiento.
    scroller.contentView.postsBoundsChangedNotifications = YES;
    [NSNotificationCenter.defaultCenter addObserverForName:NSViewBoundsDidChangeNotification object:scroller.contentView queue:nil usingBlock:^(NSNotification *n) { wake(); }];
    [pane addSubview:scroller];
}

void kyorinrin_edit_place(float x, float y, float shown, float w, float h, float size, int32_t dark) {
    NSView *root = window.contentView;
    if (!root) return;
    if (!pane) make_editor();
    NSFont *font = [NSFont monospacedSystemFontOfSize:size weight:NSFontWeightRegular];
    static int32_t painted = -1;
    if (![text.font isEqual:font] || painted != dark) {
        painted = dark;
        // Los mismos colores que `theme.blood`.
        NSColor *back = rgb(dark ? 0x080809 : 0xfafafa), *ink = rgb(dark ? 0xededee : 0x171718);
        NSMutableParagraphStyle *lines = [NSMutableParagraphStyle new];
        lines.lineHeightMultiple = 1.35;
        text.font = font;
        text.defaultParagraphStyle = lines;
        text.textColor = ink;
        text.insertionPointColor = ink;
        text.backgroundColor = scroller.backgroundColor = back;
        text.typingAttributes = @{ NSFontAttributeName : font, NSForegroundColorAttributeName : ink, NSParagraphStyleAttributeName : lines };
        [text.textStorage addAttribute:NSParagraphStyleAttributeName value:lines range:NSMakeRange(0, text.textStorage.length)];
        pane.appearance = [NSAppearance appearanceNamed:dark ? NSAppearanceNameDarkAqua : NSAppearanceNameAqua];
        pane.layer.backgroundColor = back.CGColor;
    }
    bool open = shown >= w - 0.5f;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    pane.autoresizingMask = scroller.autoresizingMask = NSViewNotSizable;
    pane.frame = NSMakeRect(x, root.isFlipped ? y : root.bounds.size.height - y - h, shown, h);
    scroller.frame = NSMakeRect(0, 0, w, h);
    // Abierto del todo, sigue a la ventana mientras se cambia de tamaño: la mitad sigue siendo la mitad.
    if (open) { pane.autoresizingMask = NSViewWidthSizable | NSViewMaxXMargin | NSViewHeightSizable; scroller.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable; }
    if (pane.superview != root) { [root addSubview:pane]; [window makeFirstResponder:text]; }
    [CATransaction commit];
}

void kyorinrin_edit_focus(void) { if (pane.superview) [window makeFirstResponder:text]; }

void kyorinrin_edit_hide(void) {
    if (!pane.superview) return;
    NSView *root = pane.superview;
    [pane removeFromSuperview];
    for (NSView *v in root.subviews) if ([v isKindOfClass:NSClassFromString(@"UiMetalView")]) { [window makeFirstResponder:v]; break; }
}

// El rectángulo de la letra `at`, en las medidas del texto.
static NSRect letter(NSUInteger at) {
    NSLayoutManager *m = text.layoutManager;
    if (!text.string.length) return NSZeroRect;
    NSUInteger glyph = [m glyphIndexForCharacterAtIndex:MIN(at, text.string.length - 1)];
    return NSOffsetRect([m lineFragmentRectForGlyphAtIndex:glyph effectiveRange:NULL], 0, text.textContainerOrigin.y);
}

void kyorinrin_edit_fill(const uint8_t *bytes, size_t len, float line) {
    if (!pane) return;
    text.string = [[NSString alloc] initWithBytes:bytes length:len encoding:NSUTF8StringEncoding] ?: @"";
    [text.undoManager removeAllActions];
    NSUInteger at = 0;
    for (int i = 0; i < (int)line && at < text.string.length; i++) at = NSMaxRange([text.string lineRangeForRange:NSMakeRange(at, 0)]);
    text.selectedRange = NSMakeRange(MIN(at, text.string.length), 0);
    // Repartido a trozos, el alto es una estimación y no se llega al final. shortcut: con un texto enorme, repartirlo entero tardaría demasiado.
    text.layoutManager.allowsNonContiguousLayout = text.string.length > 300000;
    if (!text.layoutManager.allowsNonContiguousLayout) [text.layoutManager ensureLayoutForTextContainer:text.textContainer];
    [text.layoutManager ensureLayoutForCharacterRange:NSMakeRange(0, MIN(at + 1, text.string.length))];
    [text scrollPoint:NSMakePoint(0, at ? NSMinY(letter(at)) - 8 : 0)];
    [window makeFirstResponder:text];
}

int32_t kyorinrin_edit_revision(void) { return revision; }
int32_t kyorinrin_edit_length(void) { return (int32_t)[text.string lengthOfBytesUsingEncoding:NSUTF8StringEncoding]; }
int32_t kyorinrin_edit_read(uint8_t *out, size_t cap) {
    NSUInteger used = 0;
    [text.string getBytes:out maxLength:cap usedLength:&used encoding:NSUTF8StringEncoding options:NSStringEncodingConversionAllowLossy range:NSMakeRange(0, text.string.length) remainingRange:NULL];
    return (int32_t)used;
}
int32_t kyorinrin_edit_key(void) { int32_t c = command; command = 0; return c; }

// Dónde empieza y dónde acaba, en las medidas del texto, el párrafo que empieza en `start`. El primero y el último llegan hasta los bordes.
static void paragraph(NSUInteger start, CGFloat *top, CGFloat *low) {
    NSUInteger end = NSMaxRange([text.string lineRangeForRange:NSMakeRange(start, 0)]);
    *top = start ? NSMinY(letter(start)) : 0;
    *low = end < text.string.length ? NSMinY(letter(end)) : text.frame.size.height;
}

void kyorinrin_edit_scroll(float line) {
    NSString *all = text.string;
    if (!pane || !all.length) return;
    NSUInteger start = 0;
    int n = (int)line;
    while (n > 0 && start < all.length) { start = NSMaxRange([all lineRangeForRange:NSMakeRange(start, 0)]); n--; }
    CGFloat top = 0, low = 0;
    if (start < all.length) paragraph(start, &top, &low);
    CGFloat tall = text.frame.size.height, rest = tall - scroller.contentView.bounds.size.height;
    if (rest <= 1) return;
    CGFloat y = start < all.length ? top + (low - top) * (line - (int)line) : tall;
    [scroller.contentView scrollToPoint:NSMakePoint(0, MIN(MAX(y * rest / tall, 0), rest))];
    [scroller reflectScrolledClipView:scroller.contentView];
}

int32_t kyorinrin_clock(void) {
    NSDateComponents *now = [NSCalendar.currentCalendar components:NSCalendarUnitHour | NSCalendarUnitMinute fromDate:NSDate.date];
    return (int32_t)(now.hour * 60 + now.minute);
}

float kyorinrin_edit_spot(int32_t what) {
    if (!pane) return 0;
    NSRect seen = scroller.contentView.bounds;
    CGFloat rest = text.frame.size.height - seen.size.height;
    float share = rest > 1 ? MIN(MAX(seen.origin.y / rest, 0), 1) : 0;
    if (what == 0) return share;
    NSString *all = text.string;
    if (!all.length) return 0;
    CGFloat y = seen.origin.y + share * seen.size.height;
    NSUInteger at = what == 2 ? text.selectedRange.location
        : [text.layoutManager characterIndexForGlyphAtIndex:[text.layoutManager glyphIndexForPoint:NSMakePoint(0, y - text.textContainerOrigin.y) inTextContainer:text.textContainer]];
    at = MIN(at, all.length);
    float line = 0;
    NSUInteger start = 0;
    for (NSRange r = [all rangeOfString:@"\n" options:NSLiteralSearch range:NSMakeRange(0, at)]; r.location != NSNotFound; r = [all rangeOfString:@"\n" options:NSLiteralSearch range:NSMakeRange(start, at - start)]) { line++; start = NSMaxRange(r); }
    if (what == 2) return line;
    // Un párrafo largo ocupa varios renglones: cuenta por dónde va.
    CGFloat top, low;
    paragraph(start, &top, &low);
    return line + (low > top ? MIN(MAX((y - top) / (low - top), 0), 1) : 0);
}

// Solo hace falta en Windows: aquí la firma la comprueba `codesign`.
int32_t kyorinrin_genuine(const uint8_t *path, size_t len, const uint8_t *version, size_t version_len, const uint8_t *seal, size_t seal_len) { (void)path; (void)len; (void)version; (void)version_len; (void)seal; (void)seal_len; return 0; }
// Solo hace falta en Windows: aquí los botones de la franja de arriba ya se pulsan.
void kyorinrin_clickable(const float *rects, size_t count) { (void)rects; (void)count; }
