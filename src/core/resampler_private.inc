private:
    static constexpr int kPhaseCount = 64;       // fases precalculadas del filtro sinc
    static constexpr int kTableSize = 65 * 64;   // 65 fases: la 64 es la 0 desplazada, para interpolar
    static constexpr int kTaps = 64;             // coeficientes por fase
    static constexpr double kPi = 3.14159265358979323846;
    static constexpr double kInterHz = kCpuHz / 8.0;     // 223721,59 Hz tras el promediador de 8
    static constexpr double kGroupSize = kCpuHz / kInterHz;  // ~8: tamaño de grupo para la etapa 1

    void buildFilters();

    std::array<float, kTableSize> polyphase_{};  // fase f usa [f*64, f*64+64)
    double phaseStep_ = 0.0;   // avance de fase por muestra intermedia (223721.59 Hz)
    double phase_ = 0.0;       // fase actual en [0, kPhaseCount)

    std::array<float, 8> groupBuf_{};  // acumulador del grupo de 8 muestras
    int groupIdx_ = 0;
    double groupPos_ = 0.0;            // posición fraccional dentro del grupo (para no acumular error)

    std::array<float, 256> ring_{};    // búfer circular a 223721,59 Hz (índice & 255)
    int writeIdx_ = 0;                 // próxima posición de escritura

    std::vector<float> outQueue_;      // muestras listas para drain()

    // Filtros de consola sobre la salida.
    float hpPrevIn_ = 0.0f;            // etapa anterior del paso alto (~37 Hz)
    float hpPrevOut_ = 0.0f;
    float lpPrev_ = 0.0f;              // etapa anterior del paso bajo suave (~14 kHz)
