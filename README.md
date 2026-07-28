# ExamShell

ExamShell, C alıştırmalarını gerçek bir Git teslim akışı içinde çözdüren
terminal tabanlı bir sınav motorudur. Soruyu seçer, çalışma alanını hazırlar,
yalnızca uzak depoya gönderilmiş commit'i değerlendirir ve sonucu ayrıntılı
bir iz kaydına dönüştürür.

Depoyla birlikte gelen `demo_pool/` üç özgün örnek içerir. Bu küçük havuz,
motorun baştan sona denenmesi içindir; uzun sınav planları için kendi soru
havuzunuzu eklemeniz gerekir.

## Neler sunuyor?

- Süreli ve seviyeli sınav oturumları
- Yakın zamanda sorulanları gözeten soru seçimi
- Yerel bir bare Git deposu üzerinden gerçek commit ve push akışı
- `-Wall -Wextra -Werror` ile derleme
- Dosya, sembol ve izin verilen include kontrolleri
- Referans programla bayt düzeyinde çıktı karşılaştırması
- Çökme ve zaman aşımı denetimi
- Beklenen cevabı göstermeyen kalıcı değerlendirme kayıtları
- Kaynak dosyaları değerlendirme öncesinde yedekleyip sonrasında geri yükleme
- Soru havuzunun tamamını aynı teslim hattından geçiren self-test modu

## Gereksinimler

POSIX uyumlu bir sistemde `cc`, `make`, `git` ve binutils paketindeki `nm`
komutlarının erişilebilir olması yeterlidir.

## Kurulum

```sh
git clone https://github.com/kadireren7/examshell.git
cd examshell
make
make install
```

Kurulum, `examshell` komutunu varsayılan olarak `~/.local/bin` altına koyar.
Bu dizin `PATH` içinde değilse kabuk ayarınıza ekleyin:

```sh
export PATH="$HOME/.local/bin:$PATH"
```

Projeyi kaldırmak için:

```sh
make uninstall
```

## Hızlı başlangıç

Etkileşimli menüyü açın:

```sh
examshell
```

Paketli örneklerle doğrudan kısa bir oturum başlatın:

```sh
examshell demo
```

Diğer planlar daha geniş bir havuz bekler:

```sh
examshell exam00
examshell exam01
examshell exam02
examshell final
```

| Plan | Soru | Süre | Geçme puanı |
|---|---:|---:|---:|
| `demo` | 3 | 30 dakika | 30/100 |
| `exam00` | 10 | 4 saat | 30/100 |
| `exam01` | 10 | 4 saat | 30/100 |
| `exam02` | 10 | 4 saat | 30/100 |
| `final` | 14 | 8 saat | 30/100 |

Her oturum ilk seviyeden başlar. Başarısız deneme puan düşürmez; soru
geçilene veya süre bitene kadar etkin kalır.

## Teslim akışı

Oturumlar varsayılan olarak `~/exam_workspace` altında oluşturulur:

```text
exam_workspace/
└── exam00_YYYYMMDD_HHMMSS/
    ├── rendu/                 çalışma Git deposu
    ├── exam/                  konu metinleri ve değerlendirme kayıtları
    └── github/<kullanıcı>/    yerel sınav sunucusu
```

Konumu değiştirmek için `EXAMSHELL_HOME` kullanabilirsiniz. Cevabınızı
`rendu/` içinde hazırlayıp commit'leyin ve gönderin:

```sh
git add .
git commit -m "solve exercise"
git push
```

Ardından sınav kabuğunda `grademe` yazın. Motor yalnızca sunucuya ulaşmış son
commit'i okur; commit edilmemiş veya gönderilmemiş değişiklikler değerlendirme
dışında kalır.

Oturum içindeki komutlar:

| Komut | İşlev |
|---|---|
| `grademe` | Gönderilmiş son commit'i değerlendirir |
| `logs` | Etkin sorunun deneme kayıtlarını gösterir |
| `history` | `logs` için kısa yol |
| `finish` | Oturumu bitirip sonucu gösterir |

## Kendi soru havuzunuzu kullanma

Motor varsayılan olarak `demo_pool/` dizinini tarar. Başka bir havuz seçmek
için:

```sh
EXAMSHELL_POOL=/path/to/pool examshell exam00
```

İçinde `meta.txt` ve `ref.c` bulunan her dizin bir soru sayılır. Örnek yapı:

```text
my_exercise/
├── meta.txt
├── subject.en.txt
├── subject.tr.txt
├── ref.c
├── args.txt
└── given/
```

Program soruları test argümanlarını `args.txt` içinde tutar. Fonksiyon
sorularında bunun yerine `harness.c` kullanılır. `subject.tr.txt` isteğe
bağlıdır; `given/` ise sınav tarafından sağlanacak dosyalar içindir.

`meta.txt` basit `anahtar=değer` satırlarından oluşur:

```ini
level=0
difficulty=1
type=program
files=digit_sum.c
allowed=write
syms=write
given=
```

- `level`: plan içindeki seviye, `0` ile `5` arası
- `difficulty`: aynı seviyedeki zorluk sırası, `1` ile `4` arası
- `type`: `program` veya `function`
- `files`: beklenen dosya adları; joker olarak `*.c` kullanılabilir
- `allowed`: öğrenciye gösterilen izinli fonksiyon metni
- `syms`: bağlayıcının çözmesine izin verilen harici semboller
- `given`: `given/` içinden çalışma alanına taşınacak dosyalar

İçeriklerin kullanım ve dağıtım hakkı havuzu sağlayan kişiye aittir. Motor
harici soru indirmez.

## Değerlendirme

Bir teslimin geçmesi için beklenen dosyaların bulunması, derlemenin hatasız
tamamlanması, yalnızca izinli sembol ve include'ların kullanılması, tüm test
işlemlerinin süresinde bitmesi ve üretilen çıktının referansla birebir eşleşmesi
gerekir.

Kaynaklar depo kökünde veya alt dizinlerde olabilir; dosya adları soruda
istenen adlarla eşleşmelidir. Başarısız durumda öğrenci çıktısı ve ilk farkın
konumu kayda girer, beklenen çıktı açıklanmaz.

## Geliştirme ve doğrulama

```sh
make
./examshell --selftest
./examshell --selftest 2
```

İkinci self-test komutu yalnızca seçilen seviyeyi çalıştırır. Paketli havuz
küçük olduğu için tüm sınav planlarını sınamak istediğinizde
`EXAMSHELL_POOL` ile daha geniş bir havuz seçin.

Temel kaynak düzeni:

```text
include/examshell.h   ortak veri yapıları ve bildirimler
src/pool.c            soru havuzunu tarama ve ayrıştırma
src/session.c         soru seçimi ve oturum durumu
src/repo.c            çalışma deposu ve teslim sunucusu
src/moulinette.c      derleme, denetim ve karşılaştırma
src/shell.c           oturum komutları
src/ui.c              terminal arayüzü
src/selftest.c        uçtan uca doğrulama
```

## Lisans

MIT lisansı. Ayrıntılar için [LICENSE](LICENSE) dosyasına bakın.
