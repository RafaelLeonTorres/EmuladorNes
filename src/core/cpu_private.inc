// Ayudantes privados de Cpu. Se incluye dentro de la clase, después de private:.
// Cada helper de direccionamiento hace las lecturas ciclénticas que correspondan
// y devuelve la dirección efectiva; la lectura/escritura final la hace execute.

static constexpr int rd = 1, wr = 2, rmw = 3;  // tipo de acceso que hará el llamador

// Pila: un push/pop = un ciclo real de bus.
u8 pull();
void push(u8 v);
u16 pull16();          // bajo, alto
void push16(u16 v);    // alto, bajo

void setNZ(u8 v);
void adc(u8 v);        // ADC binario (sin modo decimal)
void sbc(u8 v);        // SBC binario = ADC(~v)
void cmp(u8 reg, u8 v);
// Rotaciones puras: devuelven el valor nuevo y dejan C/N/Z listos.
u8 asl(u8 v);
u8 lsr(u8 v);
u8 rol(u8 v);
u8 ror(u8 v);
void setC(bool c);

// Direccionamiento. mode: rd (lectura), wr (escritura), rmw (lectura-modificación-escritura).
u16 addrImm();
u16 addrZp();
u16 addrZpX();
u16 addrZpY();
u16 addrAbs();
u16 addrAbsX(int mode);
u16 addrAbsY(int mode);
u16 addrIdY(int mode);
u16 addrIdX();

// Saltos.
void branch(bool taken);   // lee el desplazamiento por su cuenta
void jumpInd();
void jsr();
void rts();
void rti();

// Decodificación del 6502 (opcode = aaabbbcc).
void group1(int aaa, int bbb);
u16 address(int bbb, int mode);   // los ocho modos regulares cc == 1
void storeHigh(u16 base, u8 index, u8 reg);  // SHA/SHX/SHY/TAS con bus flotante
template <class F> void modify(u16 addr, F f);
