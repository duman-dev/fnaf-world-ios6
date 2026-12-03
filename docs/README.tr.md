# iOS 6 için FNaF World

[English](../README.md) | [Türkçe](README.tr.md) | [Deutsch](README.de.md)

**İndir (imzasız IPA): [Game Jolt](https://gamejolt.com/games/fnafworldios6/1125065)**

![iOS 6 için FNaF World](banner.jpg)

![iOS 6.0+](https://img.shields.io/badge/iOS-6.0%2B-blue) ![ARMv7](https://img.shields.io/badge/arch-ARMv7-orange) ![OpenGL ES 2.0](https://img.shields.io/badge/OpenGL%20ES-2.0-green) ![Lisans MIT](https://img.shields.io/badge/kod-MIT-lightgrey)

*FNaF World*'ün iOS 6 için, iPod touch 5. nesil hedeflenerek yapılmış resmî olmayan yerel (native) bir portu. Android sürümü bir Clickteam Fusion 2.5 çıktısıdır ve Java/Dalvik, libgdx ile Clickteam'in yerel çalışma ortamına ihtiyaç duyar; bunların hiçbiri iOS 6'da yok. Bu proje taklit (emülasyon) yapmak yerine, oyunun kullandığı Fusion 2.5 çalışma ortamı parçasını (olay yorumlayıcısı, hareketler, çarpışmalar, katmanlar, çizim) C ile yeniden yazar ve küçük bir Objective-C / OpenGL ES 2.0 kabuğuna sarar.

Sonuç, 47,85 MiB'lık bir IPA (Android APK'sı 280,35 MB). iPod touch 5'te çoğu sahnede 30 fps, en ağır sahnelerde yaklaşık 20 fps'e düşerek çalışır.

Bu depoda **yalnızca kaynak kod, betikler ve belgeler** vardır. Oyunun kendisi yoktur. Uygulamayı derlemek için kendi Android APK'nız gerekir. Bkz. [Hukuki](#-hukuki).

Motor tek bir oyun için yazıldı. Başka Fusion oyunları çalışabilir, ama eksik özellikleri tamamlamanız gerekebilir.

## 📑 İçindekiler

1. [İndirme ve kurulum](#-indirme-ve-kurulum)
2. [Performans](#-performans)
3. [Mimari](#-mimari)
4. [Paket boyutu](#-paket-boyutu)
5. [Çizim ve bellek](#-çizim-ve-bellek)
6. [Kontroller](#-kontroller)
7. [Debug menüsü](#-debug-menüsü)
8. [Derlenmiş dosya doğrulaması](#-derlenmiş-dosya-doğrulaması)
9. [Kaynaktan derleme](#-kaynaktan-derleme)
10. [Depo yapısı](#-depo-yapısı)
11. [Test ortamı](#-test-ortamı)
12. [Durum ve bilinen sorunlar](#-durum-ve-bilinen-sorunlar)
13. [Hukuki](#-hukuki)
14. [Cihazdan görüntüler](#-cihazdan-görüntüler)

## 📥 İndirme ve kurulum

IPA bu depoda değil, [Game Jolt](https://gamejolt.com/games/fnafworldios6/1125065) üzerinden dağıtılır. **İmzasızdır**, bu yüzden kurmak için jailbreak'li bir cihaz gerekir:

1. Cihazı iOS 6.x sürümüne getirip jailbreak yapın (örneğin eski cihazları kapsayan [Legacy iOS Kit](https://github.com/LukeZGD/Legacy-iOS-Kit) ile).
2. iOS sürümünüze uygun bir AppSync sürümü kurun. `installd`'nin imzasız uygulamaları kabul etmesini sağlar.
3. IPA'yı cihaza kopyalayıp IPA açabilen bir dosya yöneticisiyle (Filza, iFile) ya da `ipainstaller` ile kurun.
4. İsterseniz, imzalama aracınız iOS sürümünüzü destekliyorsa kendi sertifikanızla yeniden imzalayın.

Uygulama yalnızca yatay modda çalışır. Referans cihaz iPod touch 5'tir. iPad'de üstte ve altta siyah bantla çalışır (bantlara dokunmalar yok sayılır) ve az test edilmiştir; iPod ve iPhone tam ekran kullanır.

## 🚀 Performans

iPod touch 5'te (çift çekirdekli A5, 512 MB RAM, iOS 6.1.3), yerleşik FPS sayacıyla (debug menüsü, "Show FPS") ölçüldü. Bu elle yapılmış gözlemdir, kıyaslama testi değildir:

| Sahne türü | Tipik kare hızı |
|---|---|
| Dünya haritası, menüler, çoğu savaş | 30 fps |
| En ağır sahneler (zafer ekranları, çok parçacık) | yaklaşık 20 fps |

Oyun mantığı sabit 33 ms'lik adımlarla (30 Hz) ilerler ve `frameInterval = 2` ile çalışan bir `CADisplayLink` tarafından sürülür. Fusion'ın sayaçları ve zamanlayıcıları değişken adımla bozulduğu için yavaş karelerde telafi adımları çalıştırılır (kare başına en fazla iki). Bu yüzden ekran hızı yaklaşık 15 fps'in üzerinde kaldığı sürece oyun hızı doğru kalır; altında mantık atlanmaz, oyun yavaşlar.

Fark yaratan şeyler, yaklaşık etki sırasına göre:

* **Küçük dokular.** Spritelar 0,6x ölçekte RGBA4444 olarak saklanır. Bu, tam boyutlu RGBA8888'e göre bellek ve yükleme maliyetini yaklaşık 5 kat azaltır.
* **Küçük çizim tamponu.** Ekran, 1136 x 640'lık yerel çözünürlük yerine yaklaşık 800 piksel genişlikte RGB565 tampona çizilir.
* **Eleme (culling).** Ekran dışındaki, tamamen saydam olan veya görünmeyen döşeli arka planlar, toplu çizime ulaşmadan atlanır.
* **Toplu çizim (batching).** Tek bir dinamik dörtgen tamponu (1500 dörtgen) ve her doku/karışım dizisi için bir çizim çağrısı.
* **Doku akışı.** RAM bütçeli bir LRU önbellek, kare başına en fazla 10 çözme sınırı, betikli oynatmalardan kaydedilmiş bir ısınma listesi ve küçük bir kare başı ön yükleme.
* **Ses.** Ses oynatıcıları yeniden yaratılmak yerine yeniden kullanılır, ses yolları önbelleğe alınır.

Dolgu hızı, masaüstü test ortamının piksel sayacıyla ölçüldü: normal sahnelerde yaklaşık 1,7 ila 1,9 ekran, bulunan en kötü durum olan zafer ekranında yaklaşık 3,8 ekran üst üste çizim. Cihazın kendisinde profil çıkaramadım, bu yüzden yukarıdaki sıralamayı en iyi tahmin olarak düşünün.

## 🧱 Mimari

Android sürümü bir Clickteam Fusion çıktısıdır: libgdx ve Clickteam'in yerel kütüphaneleri (`libRuntimeNative`, `libES{1,2,3}Renderer`, dört ABI için) üzerinde duran bir Java/Dalvik kabuğu (`classes.dex`, 6,1 MB) ve bunların yorumladığı tek bir 219 MB'lık veri dosyası (`application.ccn`). Port bu yığının tamamını bırakır.

| Katman | Gerçekleştirme |
|---|---|
| Oyun verisi | `application.ccn` derleme sırasında ayrıştırılır. Görsel bankası çıkarılır (`tools/strip_ccn.py`, 7,7 MB'lık `game.ccn` üretir) ve görseller bir sprite paketine yeniden paketlenir |
| Çalışma ortamı | `engine/fw_*.c`, yaklaşık 5.100 satır C: CCN yükleyici, olay grubu yorumlayıcısı (koşullar, eylemler, ifadeler), seçim listeleri, hareket motorları, 1 bitlik çarpışma maskeleri, INI dosyaları, katmanlar ve arka planlar |
| Ana kabuk | `ios/`, yaklaşık 650 satır Objective-C (elle referans sayımı): UIKit görünümü, `CADisplayLink` döngüsü, dokunma girdisi, CoreText yazı, `AVAudioPlayer` ses |
| Çizici | LRU doku önbelleği (`PakStore`) olan OpenGL ES 2.0 toplu çizici |
| Araçlar | `tools/`, Python: CCN parça ayrıştırıcı, görsel çıkarıcı, pak oluşturucu, çarpışma maskesi oluşturucu, ses dönüştürücü |

Motor, çalışma ortamının gözlemlenebilir davranışı incelenerek yazıldı. Clickteam kaynak kodu içermez. İşin bir kısmı, davranışın verinin ima ettiğinden ince farklarla ayrıldığı yerleri bulmaktı. Örneğin:

* Olumsuzlanmış dokunma koşulları ("dokunma nesnenin üzerinde DEĞİL") sonucu ters çevirmelidir. Olumsuzlama yok sayılınca, oyunun ekrandaki çubuğu yalnızca çapraz bantlarda çalışıyordu.
* Döndürülmüş spritelara bağlı eylem noktaları sprite ile birlikte dönmelidir.
* Pinball türü hareketlerde yön, "yönü ayarla" eylemiyle açıkça verilmelidir. Yoksa Chica rainbow zıplama gibi nesneler zemini geçip düşer.
* "Ateş et" eylemiyle gizli oluşturulan nesneler gösterilmelidir. Yoksa oyuncuyu görünmeden öldürürler.

## 📦 Paket boyutu

| Bileşen | Android APK | iOS IPA | Nasıl |
|---|---:|---:|---|
| `application.ccn` (oyun verisi ve görsel bankası) | 219.360.521 B | `game.ccn` 7.722.056 B + `assets.pak` 25.685.917 B | görsel bankası çıkarıldı; yaklaşık 7.300 sprite kırpıldı, tekrarlar silindi, 0,6x ölçeklendi, ön çarpımlı ve dither'lı RGBA4444 olarak zlib ile saklandı |
| Ses (289 dosya: wav, ogg, mp3) | 52.398.681 B | 21.491.929 B (257 `.caf`, 33 `.m4a`) | 10 sn'den kısa sesler IMA4 ADPCM `.caf` (22,05 kHz mono); uzunlar AAC `.m4a` (48 kbps stereo) |
| `classes.dex` | 6.083.196 B | yok | Dalvik kabuğu gerekmiyor |
| `lib/*.so` (libgdx, Clickteam çalışma ortamı, 4 ABI) | 11.680.172 B | yok | 195.260 B'lık yerel çalıştırılabilir dosyayla değişti |
| Fontlar | 2.225.268 B | 4 TTF, APK'nızdan değiştirilmeden kopyalanır | yok |
| **Tüm dosya** | **280.352.992 B** | **50.174.323 B (47,85 MiB)** | yaklaşık 5,6 kat küçük |

## 🎨 Çizim ve bellek

* **Çizim tamponu.** Yaklaşık 800 piksel genişlikte, RGB565; ekrana birleştirici tarafından ölçeklenir. 16:9 ekranlarda 5:3'lük oyun ekranı doldurmak için gerilir (yaklaşık %7 bozulma); iPad'de bunun yerine siyah bantlı gösterilir.
* **Doku önbelleği.** Spritelar pakette sıkıştırılmış kalır, gerektiğinde çözülüp GL'ye yüklenir. Bütçe fiziksel RAM'in %20'sidir, 24 ile 64 MB arasına sıkıştırılır. En az kullanılan dokular önce atılır; bellek uyarısında önbelleğin tamamı ve boştaki ses oynatıcıları bırakılır.
* **Orijinal koordinatlar.** Motor, orijinal görsel boyutlarını, sıcak noktaları (`images.inf`) ve 1 bitlik çarpışma maskelerini (`masks.bin`) korur; böylece oyun mantığı 0,6x görsellerden etkilenmez.
* **Sabit adım.** Bkz. [Performans](#-performans).

## 🎮 Kontroller

Orijinal dokunmatik kontroller daha büyük bir ekran ve farklı bir olay düzeni için tasarlanmıştı. Port bunları şöyle değiştirir:

* **Sabit ekran çubuğu.** Ekranın sol şeridinin tamamı çubuk sayılır, parmak açısı birebir kullanılır (32 yön) ve yürüme hızı sabittir.
* **Büyütülmüş HUD butonları.** Üstteki butonlar (party, chips, bytes, options) büyütüldü ve dokunma alanları genişletildi.
* **Dört çubuk modu**, debug menüsünden değiştirilir ve açılışlar arasında hatırlanır:

| Mod | Davranış |
|---|---|
| Smooth (varsayılan) | Sabit taban, birebir parmak açısı, sabit hız |
| Classic | Orijinal oyunun çubuk mantığı, kayan taban |
| Analog | Hız, başparmağın ne kadar sürüklendiğine göre değişir (Foxy uçağı bölümü gibi) |
| D-pad | Dört ok; başparmağı kaydırmak yönü değiştirir, sınırlarda titremesin diye histerezis vardır |

## 🔧 Debug menüsü

Ekranın sol üst köşesine hızlıca beş kez dokunun. Menüde şunlar var:

* **Ekrana atla:** Start, Slots, Party, Overworld, Underground 1-4, Shop, Fishing, Clock room, Foxy fighters, Chica rainbow.
* **Oynanış:** No encounters, Force battle, Kill enemies.
* **Show FPS:** yarım saniye üzerinden ortalaması alınan ekran kare sayacı (25 fps ve üstü yeşil, 15'ten itibaren sarı, altı kırmızı).
* **Hileler, hepsi varsayılan olarak kapalı ve açılışlar arasında kaydedilir:** All characters, Unlimited tokens, All trophies.
* **Joystick mode:** yukarıdaki dört modu sırayla değiştirir.
* **Onarım araçları:** Reset trophies, Reset party 1-8, Wipe this save.

Menü ayrıca geçerli kare numarasını ve bir oyun değişkenini gösterir; hata raporlarında işe yarar.

## 🔍 Derlenmiş dosya doğrulaması

Son derlemeden iOS çapraz araç zinciriyle (`lipo`, `otool`, `size`) ve bilgisayarın `file` komutuyla alındı. Uygulama tek dilimli yerel bir ARMv7 çalıştırılabilir dosyasıdır; web görünümü ve betik motoru bağlamaz. Çıktılar İngilizce README'dekiyle aynıdır, orada gösterilir: [Binary verification](../README.md#-binary-verification).

Özet: `Mach-O armv7 executable`, `LC_VERSION_MIN_IPHONEOS 6.0`, `__TEXT` 147.456 B, çalıştırılabilir dosya 195.260 B, WebKit veya JavaScriptCore bağlantısı 0. Bağlanan çerçeveler: UIKit, Foundation, QuartzCore, OpenGLES, CoreText, CoreGraphics, AVFoundation, AudioToolbox ve libz.

## 🔨 Kaynaktan derleme

Android APK'nızın kendi kopyası gerekir. Ondan hiçbir şey bu depoda dağıtılmaz.

Gereksinimler: iOS çapraz araç zinciri olan bir Linux makinesi (`armv7-apple-ios6.0` hedefli clang ve ld; örneğin [cctools-port](https://github.com/tpoechtrager/cctools-port) ile derlenmiş) ve bir iPhoneOS SDK. `ios/build.sh` içindeki varsayılan yollar `~/tools/ios/swift/linux/iphone/bin` ve `~/tools/ios/sdks/iPhoneOS9.3.sdk`'dır; `TOOLCHAIN` ve `SDK` ile değiştirebilirsiniz. Ayrıca: `numpy` ve `pillow` kurulu Python 3, `unzip`, `ffmpeg`, `ffprobe` ve `bc`.

```sh
# 1. APK'nızı iOS varlık setine çevirin (yaklaşık 1,5 dakika).
#    game.ccn, assets.pak, images.inf, masks.bin, ses, fontlar, ikonlar üretir
#    (art/dog_cut.png varsa başlık ekranındaki gizli sürprizi de ekler).
tools/prepare_assets.sh /path/to/your/game.apk

# 2. İsteğe bağlı: başsız (headless) test ortamıyla kaydedilen doku ısınma listesi.
tools/make_hot.sh                 # build/hot.bin yazar

# 3. Derleyin ve imzasız IPA'yı paketleyin.
cd ios && ./build.sh              # build/FW6-unsigned.ipa yazar
```

APK'dan türeyen her şey `build/`, `raw/`, `extracted/` ve `ios/resources/` içinde kalır; bunların hepsi git tarafından yok sayılır.

## 📁 Depo yapısı

| Yol | İçerik |
|---|---|
| `engine/fw_*.c`, `engine/fw*.h` | C ile Fusion çalışma ortamı: yükleyici, olaylar, koşullar, eylemler, ifadeler, hareketler, çarpışmalar, çizim, joystick, HUD, debug menüsü, gizli sürpriz |
| `engine/host_linux.c`, `engine/main_linux.c`, `engine/Makefile` | Masaüstü test ortamı: yazılım çizici ve betiklenebilir sürücü |
| `engine/dev/` | Davranışı yeniden üretmek ve gerileme testi yapmak için kullanılan 159 betikli sürücü |
| `ios/` | UIKit kabuğu (`FWGameView`), GLES2 çizici ve ses (`Host`), doku önbelleği (`PakStore`), `Info.plist`, `build.sh` |
| `tools/` | Varlık hattı: CCN ayrıştırıcı, görsel çıkarma, pak oluşturucu, maske oluşturucu, ses dönüştürme, ikon yardımcıları |
| `art/dog_cut.png` | Başlık ekranındaki gizli sürprizin özgün çizimi |
| `docs/` | Banner, cihaz fotoğrafları, çevrilmiş README'ler |

## 🧪 Test ortamı

Motor masaüstünde yazılım çizicisiyle de derlenir; böylece davranış cihaz olmadan denetlenebilir:

```sh
cd engine
make fwtest && ./fwtest 2 s90 pmenu.ppm   # 2. kareden başla, 90 adım çalıştır, görüntü kaydet
make debug                                # -DFW_DEBUG, FWENV hata ayıklama anahtarlarını açar
make dev/dbg50 && ./dev/dbg50             # betikli sürücülerden birini derle ve çalıştır
```

Bu portun hatalarının çoğu böyle bulundu ve düzeltildi: bir sahneyi betikli girdiyle sür, nesne konumlarını ve olay izlerini dök, orijinalin ne yaptığıyla karşılaştır, sonra cihazda doğrula.

## 📌 Durum ve bilinen sorunlar

Bu ilk kararlı sürümdür ve geliştirme sürüyor. Bilinen eksikler:

* Fusion kare shader efektleri (bazı alanlardaki tarama çizgisi ve "parlak" görünüm) uygulanmadı.
* Dairesel hareket (jenerikte kullanılır) ve bazı nadir eylemler uygulanmadı.
* En ağır sahneler yaklaşık 20 fps'te çalışır.
* iPad desteği az test edilmiştir.

Hata raporları değerlidir. Cihazı, iOS sürümünü, ne yaptığınızı ve debug menüsünde görünen kare numarasını yazın.

## 📜 Hukuki

* *Five Nights at Freddy's* ve *FNaF World*, tüm karakterleri, görselleri, müziği ve verisiyle birlikte **Scott Cawthon**'a aittir. Geliştirmede kullanılan "Fixed" Android sürümü Flush'a aittir. Clickteam Fusion, Clickteam'in ürünüdür.
* Bu proje resmî olmayan, ücretsiz, ticari olmayan, koruma ve eğitim amaçlı bir hayran projesidir. Bunların hiçbiriyle bağlantılı değildir ve onlar tarafından desteklenmemektedir.
* Bu depo özgün kaynak kod, betikler ve belgeler ile başlık ekranındaki gizli sürprizin özgün çizimini içerir. Oyunu, oyun verisini, sesini, fontlarını veya çalıştırılabilir dosyasını **içermez**; IPA da burada dağıtılmaz.
* Banner ve cihaz görüntüleri oyunu çalışırken gösterir, bu yüzden oyunun görsellerini içermeleri kaçınılmazdır. Yalnızca bu projeyi belgelemek için konmuştur.
* Portu yalnızca kullanma hakkınız olan bir oyun kopyasıyla kullanın. Hak sahibiyseniz ve bir endişeniz varsa lütfen bir issue açın.
* Kaynak kod [MIT Lisansı](../LICENSE) ile yayımlanmıştır. Lisans oyunu veya ondan çıkarılan hiçbir şeyi kapsamaz.

Duman dev tarafından taşındı.

## 📸 Cihazdan görüntüler

iOS 6.1.3 çalıştıran bir iPod touch 5. nesilde fotoğraflandı.

<table>
<tr>
<td width="50%"><img src="screenshots/title-screen.jpg" alt="Başlık ekranı"><br>Başlık ekranı</td>
<td width="50%"><img src="screenshots/overworld.jpg" alt="Ekran çubuğuyla dünya haritası"><br>Ekran çubuğuyla dünya haritası</td>
</tr>
<tr>
<td width="50%"><img src="screenshots/battle-victory.jpg" alt="Savaş zafer ekranı"><br>Savaş zafer ekranı</td>
<td width="50%"><img src="screenshots/save-slots.jpg" alt="Kayıt slotları"><br>Kayıt slotları</td>
</tr>
<tr>
<td width="50%"><img src="screenshots/debug-menu.jpg" alt="Debug menüsü"><br>Debug menüsü (sol üst köşeye beş dokunuş)</td>
<td width="50%"></td>
</tr>
</table>
