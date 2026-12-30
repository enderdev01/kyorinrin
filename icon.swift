// Dibuja el icono: swift icon.swift SALIDA.iconset Kyorinrin.ico && iconutil -c icns SALIDA.iconset -o Kyorinrin.icns
import AppKit

let lights: [(CGFloat, CGFloat, CGFloat)] = [(255, 77, 109), (255, 165, 49), (61, 220, 132), (34, 200, 230), (77, 125, 255), (180, 92, 255)]
func light(_ t: CGFloat) -> NSColor {
    let x = (t - floor(t)) * 6, i = min(Int(x), 5), k = x - CGFloat(i), a = lights[i], b = lights[(i + 1) % 6]
    return NSColor(srgbRed: (a.0 + (b.0 - a.0) * k) / 255, green: (a.1 + (b.1 - a.1) * k) / 255, blue: (a.2 + (b.2 - a.2) * k) / 255, alpha: 1)
}
func gray(_ v: CGFloat) -> NSColor { NSColor(srgbRed: v, green: v, blue: v * 1.02, alpha: 1) }

func draw(_ size: Int, small: Bool) -> Data {
    let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: size, pixelsHigh: size, bitsPerSample: 8, samplesPerPixel: 4, hasAlpha: true, isPlanar: false, colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
    NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: rep)
    let t = NSAffineTransform()
    t.translateX(by: 0, yBy: CGFloat(size)); t.scaleX(by: CGFloat(size) / 1024, yBy: -CGFloat(size) / 1024); t.concat()
    func box(_ x: CGFloat, _ y: CGFloat, _ w: CGFloat, _ h: CGFloat, _ r: CGFloat, _ c: NSColor) { c.setFill(); NSBezierPath(roundedRect: NSRect(x: x, y: y, width: w, height: h), xRadius: r, yRadius: r).fill() }
    func dot(_ x: CGFloat, _ y: CGFloat, _ r: CGFloat, _ c: NSColor) { box(x - r, y - r, 2 * r, 2 * r, r, c) }
    box(100, 100, 824, 824, 186, gray(0.2)); box(104, 104, 816, 816, 182, gray(0.035))
    // El mismo personaje de `creature` en widgets.blood, quieto. En tamaños pequeños, solo la cabeza y más grande.
    let g = NSGraphicsContext.current!.cgContext
    typealias F = CGFloat
    func P(_ x: F, _ y: F) -> CGPoint { CGPoint(x: x, y: y) }
    func hex(_ c: Int, _ a: F = 1) -> CGColor { CGColor(srgbRed: F(c >> 16) / 255, green: F(c >> 8 & 255) / 255, blue: F(c & 255) / 255, alpha: a) }
    func make(_ f: (CGMutablePath) -> Void) -> CGPath { let p = CGMutablePath(); f(p); return p }
    func fill(_ p: CGPath, _ c: CGColor) { g.addPath(p); g.setFillColor(c); g.fillPath() }
    func fill(_ p: CGPath, _ colors: [CGColor], _ a: CGPoint, _ b: CGPoint) {
        let shade = CGGradient(colorsSpace: CGColorSpace(name: CGColorSpace.sRGB)!, colors: colors as CFArray, locations: nil)!
        g.saveGState(); g.addPath(p); g.clip(); g.drawLinearGradient(shade, start: a, end: b, options: [.drawsBeforeStartLocation, .drawsAfterEndLocation]); g.restoreGState()
    }
    func stroke(_ p: CGPath, _ w: F, _ c: CGColor) { g.addPath(p); g.setLineWidth(w); g.setLineCap(.round); g.setLineJoin(.round); g.setStrokeColor(c); g.strokePath() }
    func oval(_ x: F, _ y: F, _ rx: F, _ ry: F, _ c: CGColor) { fill(CGPath(ellipseIn: CGRect(x: x - rx, y: y - ry, width: 2 * rx, height: 2 * ry), transform: nil), c) }
    let rainbow = lights.map { CGColor(srgbRed: $0.0 / 255, green: $0.1 / 255, blue: $0.2 / 255, alpha: 1) }
    let ink = hex(0x17171c), horn = hex(0xffa531)
    g.addPath(CGPath(roundedRect: CGRect(x: 104, y: 104, width: 816, height: 816), cornerWidth: 182, cornerHeight: 182, transform: nil)); g.clip()
    let k: F = small ? 1.86 : 1.52
    g.translateBy(x: 512, y: small ? 776 : 640); g.scaleBy(x: k, y: k)
    for s: F in [-1, 1] {
        stroke(make { $0.move(to: P(s * 62, -215)); $0.addCurve(to: P(s * 108, -284), control1: P(s * 66, -256), control2: P(s * 104, -248)); $0.move(to: P(s * 78, -252)); $0.addQuadCurve(to: P(s * 70, -282), control: P(s * 68, -264)) }, small ? 20 : 14, horn)
        if !small { stroke(make { $0.move(to: P(s * 160, -70)); $0.addCurve(to: P(s * 236, -122), control1: P(s * 200, -44), control2: P(s * 228, -70)) }, 10, horn) }
    }
    if !small {
        func band(_ a: CGPoint, _ c1: CGPoint, _ c2: CGPoint, _ b: CGPoint, _ h: F, _ h2: F) -> CGPath { make { $0.move(to: a); $0.addCurve(to: b, control1: c1, control2: c2); $0.addLine(to: P(b.x, b.y + h2)); $0.addCurve(to: P(a.x, a.y + h), control1: P(c2.x, c2.y + h2), control2: P(c1.x, c1.y + h)); $0.closeSubpath() } }
        let neck = band(P(150, -60), P(150, 30), P(-160, -40), P(-160, 62), 90, 120)
        fill(neck, rainbow, P(170, 0), P(-170, 0)); fill(neck, hex(0, 0.14))
        fill(band(P(-160, 62), P(-160, 140), P(160, 20), P(160, 120), 160, 160), [hex(0xffffff), hex(0xdcdce5)], P(-150, 0), P(170, 0))
        stroke(make { $0.move(to: P(-112, 126)); $0.addCurve(to: P(36, 114), control1: P(-66, 132), control2: P(-10, 118)) }, 15, hex(0x2b2b33))
    }
    let head = make { $0.move(to: P(-172, -190)); $0.addQuadCurve(to: P(-138, -224), control: P(-172, -224)); $0.addLine(to: P(116, -224)); $0.addLine(to: P(172, -168)); $0.addLine(to: P(172, -54)); $0.addQuadCurve(to: P(138, -20), control: P(172, -20)); $0.addLine(to: P(-138, -20)); $0.addQuadCurve(to: P(-172, -54), control: P(-172, -20)); $0.closeSubpath() }
    fill(head, [hex(0xffffff), hex(0xe6e6ee)], P(0, -220), P(0, -20))
    fill(make { $0.move(to: P(116, -224)); $0.addLine(to: P(116, -188)); $0.addQuadCurve(to: P(136, -168), control: P(116, -168)); $0.addLine(to: P(172, -168)); $0.closeSubpath() }, hex(0xb4b4c2))
    let hash = make { for (a, b) in [(P(-17, -147), P(-5, -207)), (P(5, -147), P(17, -207)), (P(-26, -166), P(23, -166)), (P(-23, -188), P(26, -188))] { $0.move(to: a); $0.addLine(to: b) } }
    fill(hash.copy(strokingWithWidth: small ? 14 : 11, lineCap: .butt, lineJoin: .miter, miterLimit: 4), rainbow, P(-30, 0), P(30, 0))
    for s: F in [-1, 1] {
        let x = s * 50, y: F = -96, e: F = small ? 1.25 : 1
        oval(x, y, 16 * e, 22.5 * e, ink); oval(x + 5.6 * e, y - 8.8 * e, 6.3 * e, 6.9 * e, hex(0xffffff))
        if !small { oval(x - 5, y + 8.8, 3, 3, hex(0xffffff, 0.8)) }
        oval(s * 92, y + 31, 17.5, 10.6, hex(0xff4d6d, 0.32))
    }
    stroke(make { $0.move(to: P(-12.5, -75)); $0.addQuadCurve(to: P(12.5, -75), control: P(0, -58)) }, small ? 9 : 6.3, ink)
    return rep.representation(using: .png, properties: [:])!
}

let out = CommandLine.arguments[1]
try FileManager.default.createDirectory(atPath: out, withIntermediateDirectories: true)
for n in [16, 32, 128, 256, 512] {
    try draw(n, small: n <= 64).write(to: URL(fileURLWithPath: "\(out)/icon_\(n)x\(n).png"))
    try draw(n * 2, small: n * 2 <= 64).write(to: URL(fileURLWithPath: "\(out)/icon_\(n)x\(n)@2x.png"))
}

// En macOS el icono lleva un margen transparente; en Windows se vería pequeño, así que se recorta.
let big = [false, true].map { NSBitmapImageRep(data: draw(1024, small: $0))!.cgImage!.cropping(to: CGRect(x: 84, y: 84, width: 856, height: 856))! }
let sizes = [16, 20, 24, 32, 40, 48, 64, 128, 256]
let images = sizes.map { n -> Data in
    let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: n, pixelsHigh: n, bitsPerSample: 8, samplesPerPixel: 4, hasAlpha: true, isPlanar: false, colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
    let g = NSGraphicsContext(bitmapImageRep: rep)!
    g.cgContext.interpolationQuality = .high
    g.cgContext.draw(big[n <= 64 ? 1 : 0], in: CGRect(x: 0, y: 0, width: n, height: n))
    return rep.representation(using: .png, properties: [:])!
}
var ico = Data()
func put(_ v: Int, _ bytes: Int) { for i in 0..<bytes { ico.append(UInt8(v >> (8 * i) & 255)) } }
put(0, 2); put(1, 2); put(sizes.count, 2)
var at = 6 + 16 * sizes.count
for (n, image) in zip(sizes, images) { put(n % 256, 1); put(n % 256, 1); put(0, 2); put(1, 2); put(32, 2); put(image.count, 4); put(at, 4); at += image.count }
for image in images { ico.append(image) }
try ico.write(to: URL(fileURLWithPath: CommandLine.arguments[2]))
