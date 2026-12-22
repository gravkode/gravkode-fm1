// SPDX-License-Identifier: MPL-2.0
// A PDF's pages as pictures: pdfpng FILE.pdf OUTDIR SCALE [FROM [TO]] (macOS)
import Foundation
import PDFKit
let a = CommandLine.arguments; let doc = PDFDocument(url: URL(fileURLWithPath: a[1]))!; let scale = CGFloat(Double(a[3]) ?? 1.0)
let from = a.count > 4 ? Int(a[4])! : 1, to = a.count > 5 ? min(Int(a[5])!, doc.pageCount) : doc.pageCount
print("pages \(doc.pageCount)")
if from <= to { for n in from...to { autoreleasepool {
  let p = doc.page(at: n - 1)!, r = p.bounds(for: .mediaBox), w = Int(r.width * scale), h = Int(r.height * scale)
  let c = CGContext(data: nil, width: w, height: h, bitsPerComponent: 8, bytesPerRow: 0, space: CGColorSpaceCreateDeviceRGB(), bitmapInfo: CGImageAlphaInfo.noneSkipLast.rawValue)!
  c.setFillColor(CGColor(red: 1, green: 1, blue: 1, alpha: 1)); c.fill(CGRect(x: 0, y: 0, width: w, height: h)); c.scaleBy(x: scale, y: scale); p.draw(with: .mediaBox, to: c)
  let d = CGImageDestinationCreateWithURL(URL(fileURLWithPath: String(format: "%@/p%03d.png", a[2], n)) as CFURL, "public.png" as CFString, 1, nil)!
  CGImageDestinationAddImage(d, c.makeImage()!, nil); CGImageDestinationFinalize(d) } } }
