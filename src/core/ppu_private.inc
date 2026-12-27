// Registros de scroll y búfer
u16 v_ = 0, t_ = 0;        // 15 bits: yyy NN YYYYY XXXXX
u8 x_ = 0;                 // desplazamiento fino X (0-7)
bool w_ = false;           // toggle $2005/$2006
u8 readBuffer_ = 0;        // búfer de $2007
bool suppressVbl_ = false; // lectura de $2002 justo al empezar el vblank
u64 lastVramRead_ = 0;     // punto de la última lectura efectiva de $2007
bool rendering_ = false;   // dibujo activo (con retardo de un punto)
bool oddFrame_ = false;    // alterna en la línea 261: el primer cuadro es par

// Bus interno con caída
static constexpr u64 kBusDecay = 3220000; // ~600 ms en puntos de PPU
u8 busValue_ = 0;
std::array<u64, 8> busRefresh_{};         // punto en que cada bit se puso a 1
u8 busPeek() const;                       // valor vivo (bit vencido = 0)
void busDrive(u8 value, int lo, int hi);  // pone [lo,hi] de value en el bus y los refresca

// Memoria interna de la PPU
bool ownNametables_ = false, lineHooks_ = false;  // lo que pide el cartucho (ver Mapper)
int mirrored(u16 addr) const;             // $2000-$3EFF -> tabla física 0-3
static u8 paletteIndex(u16 addr) {        // espejos de la paleta: $10/$14/$18/$1C -> $00/$04/$08/$0C
    u8 i = static_cast<u8>(addr & 0x1F);
    return (i & 0x13) == 0x10 ? static_cast<u8>(i & 0x0F) : i;
}
u8 readMem(u16 addr);                     // avisa al mapper antes de leer
void writeMem(u16 addr, u8 value);        // avisa al mapper antes de escribir
void incrementV();                        // paso 1 o 32; durante el dibujo, X e Y a la vez

// Registros
void writeCtrl(u8 value);
void writeMask(u8 value);
void writeOamData(u8 value);
void readOamData(u8& value);
void writeScroll(u8 value);
void writeVramAddr(u8 value);
void readVramData(u8& value);
void writeVramData(u8 value);
u8 openBus() const;

// Fondo y sprites
void incrementX();                        // coarse X; en 31 cambia de nametable
void incrementY();                        // fine Y y coarse Y con los topes 29 y 31
void shiftTileRegisters();                // desplaza los 4 registros de 16 bits
void loadTileRegisters();                 // carga los registros con el azulejo leído
void fetchTile();                         // lecturas del fondo en puntos 1-256 y 321-336
void evaluateSprites();                   // búsqueda de sprites de la próxima línea (1-256)
void fetchSprites();                      // patrones de los sprites activos (257-320)
void renderPixel();                       // mezcla fondo y sprites en el píxel dot-1
void hblankDot();                         // puntos 257-340: sprites y primeros azulejos de la línea siguiente

// Los sprites de la línea no cambian mientras se dibuja: se componen una vez y cada píxel solo consulta.
// Cada byte: color (bits 0-1), paleta (2-3), detrás del fondo (5) y si es el sprite 0 (6). 0 = nada.
void buildSpriteLine();
std::array<u8, kScreenW> spriteLine_{};
bool spriteLineDirty_ = true;             // cambiaron los planos; no se guarda en el estado

u32 pixelColor(u8 color) const;           // aplica máscara y énfasis
using ColorTable = std::array<u32, 512>;  // 8 énfasis x 64 colores
static ColorTable expandColors(const u32* base64);
static const ColorTable& builtinColors();
ColorTable colors_ = builtinColors();     // opción: no se guarda en el estado
bool drawing() const { return rendering_ && (scanline < 240 || scanline == 261); }

// Estado del fondo en vuelo
u8 tileLatched_ = 0;                      // azulejo recién leído de la nametable
u8 attrBits_ = 0;                         // 2 bits de atributo del azulejo
u8 tilePatternLo_ = 0, tilePatternHi_ = 0;
u16 shiftPatternLo_ = 0, shiftPatternHi_ = 0;
u16 shiftAttrLo_ = 0, shiftAttrHi_ = 0;

// Estado de la evaluación de sprites
u8 n_ = 0;                                // índice OAM en curso (0-63)
u8 m_ = 0;                                // byte del sprite en curso (0-3)
u8 oam2Pos_ = 0;                          // sprites almacenados en oam2_
u8 oamBuffer_ = 0;                        // byte de OAM en vuelo
u8 spriteCountNext_ = 0;                  // sprites activos en la próxima línea
bool inRange_ = false;                    // sprite actual toca esta línea
bool evalDone_ = false;                   // sin más sprites que evaluar
int bugCounter_ = 0;                      // comportamiento del chip con > 32
bool sprite0Next_ = false;                // sprite 0 evaluado para la próxima línea
bool sprite0Line_ = false;                // sprite 0 activo en esta línea

// Planos de los sprites activos en la línea actual
u8 spriteCount_ = 0;
std::array<u8, 8> spriteLo_{}, spriteHi_{}, spriteAttr_{}, spriteX_{};

// Sin límite de 8 (spriteLimit = false): los que el chip descarta. No se guardan en el estado.
void fetchExtraSprites();                 // en el punto 320, tras fetchSprites
std::array<u8, 56> extraLo_{}, extraHi_{}, extraAttr_{}, extraX_{};
int extraCount_ = 0;
