#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

const int M = 32;  // потужність алфавіту
const std::string ALPHA = "абвгдежзийклмнопрстуфхцчшщъыьэюя";

const double FREQ[M] = {0.0801, 0.0159, 0.0454, 0.0170, 0.0298, 0.0845, 0.0094, 0.0165, 0.0735, 0.0121, 0.0349,
                        0.0440, 0.0321, 0.0670, 0.1097, 0.0281, 0.0473, 0.0547, 0.0626, 0.0262, 0.0026, 0.0097,
                        0.0048, 0.0144, 0.0073, 0.0036, 0.0037, 0.0190, 0.0174, 0.0032, 0.0064, 0.0201};

// --- Допоміжні функції роботи з UTF-8 ---
std::vector<int> textToCodes(const std::string& utf8text) {
  std::map<std::string, int> code;
  size_t pos = 0, idx = 0;
  while (pos < ALPHA.size()) {
    unsigned char c = ALPHA[pos];
    size_t len = 1;
    if ((c & 0x80) == 0)
      len = 1;
    else if ((c & 0xE0) == 0xC0)
      len = 2;
    else if ((c & 0xF0) == 0xE0)
      len = 3;
    else if ((c & 0xF8) == 0xF0)
      len = 4;
    code[ALPHA.substr(pos, len)] = (int)idx;
    pos += len;
    idx++;
  }

  std::vector<int> result;
  size_t i = 0;
  while (i < utf8text.size()) {
    unsigned char c = utf8text[i];
    size_t len = 1;
    if ((c & 0x80) == 0)
      len = 1;
    else if ((c & 0xE0) == 0xC0)
      len = 2;
    else if ((c & 0xF0) == 0xE0)
      len = 3;
    else if ((c & 0xF8) == 0xF0)
      len = 4;
    if (i + len > utf8text.size()) break;
    std::string sym = utf8text.substr(i, len);
    auto it = code.find(sym);
    if (it != code.end()) {
      result.push_back(it->second);
    }
    i += len;
  }
  return result;
}

std::string codesToText(const std::vector<int>& codes) {
  std::vector<std::string> letters;
  size_t pos = 0;
  while (pos < ALPHA.size()) {
    unsigned char c = ALPHA[pos];
    size_t len = 1;
    if ((c & 0x80) == 0)
      len = 1;
    else if ((c & 0xE0) == 0xC0)
      len = 2;
    else if ((c & 0xF0) == 0xE0)
      len = 3;
    else if ((c & 0xF8) == 0xF0)
      len = 4;
    letters.push_back(ALPHA.substr(pos, len));
    pos += len;
  }
  std::string out;
  for (int c : codes) out += letters[c];
  return out;
}

// --- Математичні методи аналізу ---
double indexOfCoincidence(const std::vector<int>& y) {
  long long n = (long long)y.size();
  if (n < 2) return 0.0;
  long long cnt[M] = {0};
  for (int c : y) cnt[c]++;
  double s = 0.0;
  for (int t = 0; t < M; t++) s += (double)cnt[t] * (cnt[t] - 1);
  return s / ((double)n * (n - 1));
}

std::vector<std::vector<int>> splitBlocks(const std::vector<int>& y, int r) {
  std::vector<std::vector<int>> blocks(r);
  for (size_t i = 0; i < y.size(); i++) blocks[i % r].push_back(y[i]);
  return blocks;
}

double avgIndexForPeriod(const std::vector<int>& y, int r) {
  auto blocks = splitBlocks(y, r);
  double s = 0.0;
  int cnt = 0;
  for (auto& b : blocks) {
    if (b.size() >= 2) {
      s += indexOfCoincidence(b);
      cnt++;
    }
  }
  return cnt ? s / cnt : 0.0;
}

long long coincidenceStat(const std::vector<int>& y, int r) {
  long long d = 0;
  for (size_t i = 0; i + r < y.size(); i++)
    if (y[i] == y[i + r]) d++;
  return d;
}

// --- ФУНКЦІЯ ШИФРУВАННЯ ---
std::string encrypt(const std::vector<int>& x, const std::vector<int>& key) {
  std::vector<int> y(x.size());
  int r = (int)key.size();
  for (size_t i = 0; i < x.size(); i++) {
    y[i] = (x[i] + key[i % r]) % M;
  }
  return codesToText(y);
}

// --- ФУНКЦІЯ РОЗШИФРУВАННЯ ---
std::vector<int> decrypt(const std::vector<int>& y, const std::vector<int>& key) {
  std::vector<int> x(y.size());
  int r = (int)key.size();
  for (size_t i = 0; i < y.size(); i++) {
    x[i] = ((y[i] - key[i % r]) % M + M) % M;
  }
  return x;
}

// =====================================================================
// ЧАСТИНА 1: Шифрування та дешифрування за допомогою відомих ключів
// =====================================================================
void runPart1() {
  std::cout << "\n================ [ ЧАСТИНА 1: ШИФРУВАННЯ ТА ДЕШИФРУВАННЯ ] ================\n";

  std::ifstream fin("mytext.txt", std::ios::binary);
  if (!fin) {
    std::cerr << "Помилка: Не вдалося відкрити файл mytext.txt!\n";
    return;
  }
  std::stringstream ss;
  ss << fin.rdbuf();
  std::vector<int> x = textToCodes(ss.str());

  std::cout << "Довжина відкритого тексту: " << x.size() << " літер.\n";
  std::cout << std::fixed << std::setprecision(5);
  std::cout << "Індекс відповідності ВІДКРИТОГО тексту: " << indexOfCoincidence(x) << "\n\n";

  // Створюємо папки, якщо вони ще не існують
  std::filesystem::create_directory("encrypted_files");
  std::filesystem::create_directory("decrypted_files");

  // Набір ключів за умовою: r=2, r=3, r=4, r=5 та довгий (10-20)
  std::vector<std::string> keys = {"да", "три", "море", "разум", "криптография"};

  std::cout << "--- Результати роботи алгоритмів та індекси відповідності ---\n";
  for (const std::string& k_str : keys) {
    std::vector<int> key_codes = textToCodes(k_str);
    int r_len = (int)key_codes.size();

    // 1. Шифруємо
    std::string ciphertext = encrypt(x, key_codes);
    std::vector<int> cipher_codes = textToCodes(ciphertext);
    double I_cipher = indexOfCoincidence(cipher_codes);

    // 2. Дешифруємо назад
    std::vector<int> decrypted_codes = decrypt(cipher_codes, key_codes);
    std::string decrypted_text = codesToText(decrypted_codes);

    std::cout << "Ключ: \"" << std::setw(12) << std::left << k_str << "\" "
              << "(r = " << std::setw(2) << r_len << ") "
              << "-> I_cipher = " << I_cipher;

    if (decrypted_codes == x) {
      std::cout << " [ВІДНОВЛЕНО УСПІШНО ✔]";
    } else {
      std::cout << " [ПОМИЛКА ДЕШИФРУВАННЯ ❌]";
    }
    std::cout << "\n";

    // Зберігаємо зашифрований текст у папку encrypted_files
    std::ofstream fout_enc("encrypted_files/cipher_r_" + std::to_string(r_len) + ".txt");
    fout_enc << ciphertext;

    // Зберігаємо розшифрований текст у папку decrypted_files
    std::ofstream fout_dec("decrypted_files/decrypted_r_" + std::to_string(r_len) + ".txt");
    fout_dec << decrypted_text;
  }
  std::cout << "\n[Успішно] Файли збережено в папки 'encrypted_files/' та 'decrypted_files/'\n";
}

// =====================================================================
// ЧАСТИНА 2: Криптоаналіз наданого шифртексту
// =====================================================================
void runPart2(const std::string& filename) {
  std::cout << "\n================ [ ЧАСТИНА 2: КРИПТОАНАЛІЗ ] ================\n";

  std::ifstream fin(filename, std::ios::binary);
  if (!fin) {
    std::cerr << "Помилка: Не вдалося відкрити файл " << filename << "!\n";
    return;
  }
  std::stringstream ss;
  ss << fin.rdbuf();
  std::vector<int> y = textToCodes(ss.str());
  long long n = (long long)y.size();

  std::cout << "Довжина шифртексту (літер алфавіту): " << n << std::endl;

  // Створюємо папку для результатів дешифрування (на випадок, якщо режим 2 запущено окремо)
  std::filesystem::create_directory("decrypted_files");

  double Ilang = 0.0;
  for (int t = 0; t < M; t++) Ilang += FREQ[t] * FREQ[t];
  double I0 = 1.0 / M;
  std::cout << std::fixed << std::setprecision(5);
  std::cout << "Теоретичний I(мова) = " << Ilang << "   I0 (рівноімовірний алфавіт) = " << I0 << std::endl;

  const int RMAX = 30;
  std::vector<double> Ir(RMAX + 1, 0.0);
  for (int r = 1; r <= RMAX; r++) Ir[r] = avgIndexForPeriod(y, r);

  std::vector<long long> Dr(RMAX + 1, 0);
  for (int r = 1; r <= RMAX; r++) Dr[r] = coincidenceStat(y, r);

  int bestR = 2;
  long long bestD = -1;
  for (int r = 2; r <= RMAX; r++) {
    if (Dr[r] > bestD) {
      bestD = Dr[r];
      bestR = r;
    }
  }
  std::cout << "\nНайбільш імовірна довжина ключа (за максимумом D_r, r>=2): r = " << bestR << " (D_r=" << bestD << ", I_r=" << Ir[bestR] << ")\n";

  int KEY_LEN = bestR;
  auto blocks = splitBlocks(y, KEY_LEN);

  // Метод А
  int xStarIdx = 14;  // 'о'
  std::vector<int> keyA(KEY_LEN);
  for (int i = 0; i < KEY_LEN; i++) {
    long long cnt[M] = {0};
    for (int c : blocks[i]) cnt[c]++;
    int yStar = 0;
    for (int t = 1; t < M; t++)
      if (cnt[t] > cnt[yStar]) yStar = t;
    keyA[i] = ((yStar - xStarIdx) % M + M) % M;
  }

  // Метод B
  std::vector<int> keyB(KEY_LEN);
  for (int i = 0; i < KEY_LEN; i++) {
    long long cnt[M] = {0};
    for (int c : blocks[i]) cnt[c]++;
    double bestVal = -1.0;
    int bestG = 0;
    for (int g = 0; g < M; g++) {
      double s = 0.0;
      for (int t = 0; t < M; t++) s += FREQ[t] * cnt[(t + g) % M];
      if (s > bestVal) {
        bestVal = s;
        bestG = g;
      }
    }
    keyB[i] = bestG;
  }

  auto printKey = [&](const std::vector<int>& key) { return codesToText(key); };

  std::cout << "\nКлюч (метод А): " << printKey(keyA) << std::endl;
  std::cout << "Ключ (метод B): " << printKey(keyB) << std::endl;

  std::vector<int> xA = decrypt(y, keyA);
  std::vector<int> xB = decrypt(y, keyB);

  std::cout << "\n--- Фрагмент розшифрування (метод B), перші 150 літер ---\n";
  std::vector<int> fragB(xB.begin(), xB.begin() + std::min((size_t)150, xB.size()));
  std::cout << codesToText(fragB) << "..." << std::endl;

  // Складаємо зламані тексти в папку decrypted_files/
  std::ofstream foutA("decrypted_files/decrypted_methodA.txt");
  foutA << codesToText(xA);
  std::ofstream foutB("decrypted_files/decrypted_methodB.txt");
  foutB << codesToText(xB);
  std::cout << "\nПовні тексти збережено в 'decrypted_files/decrypted_methodA.txt' та 'decrypted_files/decrypted_methodB.txt'\n";
}

// =====================================================================
int main(int argc, char** argv) {
  if (argc < 2) {
    std::cout << "Використання програми:\n"
              << "  " << argv[0] << " 1       -> Запустити Частину 1 (Шифрування та дешифрування власного тексту)\n"
              << "  " << argv[0] << " 2 [файл] -> Запустити Частину 2 (Криптоаналіз, за замовчуванням ciphertext.txt)\n";
    return 0;
  }

  std::string mode = argv[1];

  if (mode == "1") {
    runPart1();
  } else if (mode == "2") {
    std::string cipherFile = "ciphertext.txt";
    if (argc > 2) {
      cipherFile = argv[2];
    }
    runPart2(cipherFile);
  } else {
    std::cerr << "Помилка: Невідомий режим '" << mode << "'. Використовуйте 1 або 2.\n";
    return 1;
  }

  return 0;
}
