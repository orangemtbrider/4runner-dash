// QR code to PNG with macOS's built-in Core Image (nothing to install).
//   printf %s "<text>" | swift qr.swift out.png
import CoreImage
import AppKit

// The text comes on stdin (not the command line, so it never shows in `ps`).
let args = CommandLine.arguments
let input = FileHandle.standardInput.readDataToEndOfFile()
guard args.count == 2, !input.isEmpty,
      let text = String(data: input, encoding: .utf8)?.trimmingCharacters(in: .whitespacesAndNewlines),
      let data = text.data(using: .utf8) else {
    FileHandle.standardError.write("usage: printf %s TEXT | swift qr.swift OUT.png\n".data(using: .utf8)!)
    exit(2)
}
let f = CIFilter(name: "CIQRCodeGenerator")!
f.setValue(data, forKey: "inputMessage")
f.setValue("M", forKey: "inputCorrectionLevel")
guard let img = f.outputImage?.transformed(by: CGAffineTransform(scaleX: 12, y: 12)) else { exit(1) }
let rep = NSBitmapImageRep(ciImage: img)
guard let png = rep.representation(using: .png, properties: [:]) else { exit(1) }
try! png.write(to: URL(fileURLWithPath: args[1]))
