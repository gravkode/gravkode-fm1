// SPDX-License-Identifier: MPL-2.0
// Each PDF's QR codes read by the machine, its links counted, those that lead nowhere named (macOS; PDFKit, Vision):
//   swiftc -O -o /tmp/pdf_links docs/tools/pdf_links.swift && /tmp/pdf_links docs/dist/*.pdf
import PDFKit
import Vision
for path in CommandLine.arguments.dropFirst() {
  guard let d = PDFDocument(url: URL(fileURLWithPath: path)) else { print("no", path); continue }
  let name = (path as NSString).lastPathComponent
  var urls = [String: Int](), inner = 0, dead = 0
  for i in 0..<d.pageCount {
    let p = d.page(at: i)!
    for a in p.annotations {
      if let u = a.url ?? (a.action as? PDFActionURL)?.url { urls[u.absoluteString, default: 0] += 1 }
      else if let g = a.destination ?? (a.action as? PDFActionGoTo)?.destination { inner += 1; if g.page == nil { dead += 1; print(name, "dead link on page", i + 1) } }
      else if a.type == "Link" { dead += 1; print(name, "link to nowhere on page", i + 1) }
    }
    let b = p.bounds(for: .mediaBox), k: CGFloat = 1.6
    let w = Int(b.width * k), h = Int(b.height * k)
    let c = CGContext(data: nil, width: w, height: h, bitsPerComponent: 8, bytesPerRow: 0, space: CGColorSpaceCreateDeviceRGB(), bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!
    c.setFillColor(CGColor(red: 1, green: 1, blue: 1, alpha: 1)); c.fill(CGRect(x: 0, y: 0, width: w, height: h)); c.scaleBy(x: k, y: k)
    p.draw(with: .mediaBox, to: c)
    let r = VNDetectBarcodesRequest(); r.symbologies = [.qr]
    try? VNImageRequestHandler(cgImage: c.makeImage()!).perform([r])
    for o in r.results ?? [] { print(name, "p.\(i + 1) QR", o.payloadStringValue ?? "?") }
  }
  print(name, d.pageCount, "pages; outline", d.outlineRoot?.numberOfChildren ?? 0, "; inner links", inner, "dead", dead)
  for (u, n) in urls.sorted(by: { $0.key < $1.key }) { print("  ", n, u) }
}
