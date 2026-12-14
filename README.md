# Basit CAD (Qt 6 / C++)

Çizgi, kare, daire ve yay çizen küçük bir CAD programı.

- Geri al / ileri al (Ctrl+Z / Ctrl+Y)
- DXF kaydet (dışa aktar) ve DXF aç (içe aktar), R12 ASCII biçimi. AutoCAD, LibreCAD ve QCAD açabilir.
- Izgaraya yapışma, yakınlaştırma, kaydırma

## Kullanım

| Araç | Kısayol | Nasıl çizilir |
|---|---|---|
| Çizgi | L | 2 tıklama: başlangıç, bitiş |
| Kare | R | 2 tıklama: iki köşe (Shift basılıysa dikdörtgen olur) |
| Daire | C | 2 tıklama: merkez, yarıçap |
| Yay | A | 3 tıklama: merkez, başlangıç, bitiş (saat yönünün tersine) |

- Tekerlek: yakınlaştırma. Orta tuş veya Alt+sol tuş ile sürükleme: kaydırma
- Sağ tık veya Esc: çizimi iptal eder
- F: tümünü gösterir. F9: ızgaraya yapışmayı açar/kapatır

## Derleme

### 1) Qt Creator ile (en kolayı)
1. https://www.qt.io/download-qt-installer adresinden **Qt Online Installer**'ı indirin (ücretsiz hesap gerekir).
2. Kurulumda **Qt 6.x** altından derleyiciyi seçin: Windows'ta *MinGW 64-bit*. Qt Creator otomatik gelir.
3. Qt Creator'ı açın, **File → Open File or Project** ile bu klasördeki `CMakeLists.txt` dosyasını seçin.
4. Kit olarak *Desktop Qt 6.x MinGW 64-bit* seçip **Configure Project**'e tıklayın.
5. Sol alttaki yeşil ▶ (Ctrl+R) ile derleyip çalıştırın.

### 2) Komut satırı ile
```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/mingw_64   # Qt'nin kurulu olduğu yol
cmake --build build --config Release
```
Linux (Ubuntu/Debian) için: `sudo apt install qt6-base-dev cmake g++` komutunu çalıştırın. Ardından `cmake -S . -B build && cmake --build build` ile derleyin.

Windows'ta .exe'yi başka bir bilgisayarda çalıştırmak için Qt DLL'leri gerekir:
`windeployqt BasitCAD.exe`

### 3) GitHub ile otomatik derleme (bilgisayarınıza hiçbir şey kurmadan)
1. GitHub'da yeni bir depo (repository) açın.
2. Bu klasörün tamamını yükleyin. `.github/workflows/build.yml` dosyasının da gittiğinden emin olun:
   ```bash
   git init
   git add .
   git commit -m "ilk sürüm"
   git branch -M main
   git remote add origin https://github.com/KULLANICI_ADINIZ/BasitCAD.git
   git push -u origin main
   ```
3. Depoda **Actions** sekmesine girin. "Derle" işi kendiliğinden başlar (5–10 dk sürer).
4. İş bitince çalıştırmayı açın. En alttaki **Artifacts** bölümünden **BasitCAD-Windows** zip'ini indirin. İçindeki `BasitCAD.exe` doğrudan çalışır.
