#!/usr/bin/env bash
# Corre la batería de ROMs de prueba. Uso: tests/suite.sh <ejecutable headless> <carpeta nes-test-roms>
H="$1"; R="$2"; ok=0; bad=0
row() { if [ "$1" = 0 ]; then ok=$((ok+1)); echo "  PASA   $2"; else bad=$((bad+1)); echo "  FALLA  $2"; [ -n "$3" ] && echo "$3" | head -${LINES_MAX:-12} | sed 's/^/         /'; fi; }
status() { local out; out=$(timeout 120 "$H" "$R/$1" --blargg --frames "${2:-3600}" 2>&1); row $? "$1" "$out"; }
screen() { local out; out=$(timeout 60 "$H" "$R/$1" --text --frames "${3:-900}" 2>&1); echo "$out" | grep -qE "$2"; row $? "$1" "$out"; }
echo CPU
status instr_test-v5/all_instrs.nes 5000; status instr_timing/instr_timing.nes 3000
status cpu_dummy_writes/cpu_dummy_writes_oam.nes; status cpu_dummy_writes/cpu_dummy_writes_ppumem.nes
screen cpu_dummy_reads/cpu_dummy_reads.nes 'Passed|PASSED'
status cpu_interrupts_v2/cpu_interrupts.nes; status cpu_reset/ram_after_reset.nes; status cpu_reset/registers.nes
for t in 1.Branch_Basics 2.Backward_Branch 3.Forward_Branch; do screen branch_timing_tests/$t.nes '\$01|PASSED'; done
echo PPU
for t in 01-vbl_basics 02-vbl_set_time 03-vbl_clear_time 04-nmi_control 05-nmi_timing 06-suppression 07-nmi_on_timing 08-nmi_off_timing 09-even_odd_frames 10-even_odd_timing; do status ppu_vbl_nmi/rom_singles/$t.nes; done
for t in palette_ram sprite_ram vbl_clear_time vram_access; do screen blargg_ppu_tests_2005.09.15b/$t.nes '\$01'; done
for t in 01.basics 02.alignment 03.corners 04.flip 05.left_clip 06.right_edge 07.screen_bottom 08.double_height 09.timing_basics 10.timing_order 11.edge_timing; do screen sprite_hit_tests_2005.10.05/$t.nes 'PASSED|\$01'; done
for t in 1.Basics 2.Details 3.Timing 4.Obscure 5.Emulator; do screen sprite_overflow_tests/$t.nes 'PASSED|\$01'; done
status ppu_open_bus/ppu_open_bus.nes; status ppu_read_buffer/test_ppu_read_buffer.nes; status oam_read/oam_read.nes; status oam_stress/oam_stress.nes 6000
echo APU
for t in 1-len_ctr 2-len_table 3-irq_flag 4-jitter 5-len_timing 6-irq_flag_timing 7-dmc_basics 8-dmc_rates; do status apu_test/rom_singles/$t.nes; done
for t in 01.len_ctr 02.len_table 03.irq_flag 04.clock_jitter 05.len_timing_mode0 06.len_timing_mode1 07.irq_flag_timing 08.irq_timing 09.reset_timing 10.len_halt_timing 11.len_reload_timing; do screen blargg_apu_2005.07.30/$t.nes '\$01'; done
for t in 4015_cleared 4017_timing 4017_written irq_flag_cleared len_ctrs_enabled works_immediately; do status apu_reset/$t.nes; done
echo DMA
# Las de $2007 aceptan varios resultados según la alineación CPU-PPU: se comparan sus sumas
screen dmc_dma_during_read4/dma_2007_read.nes '159A7A8F|5E3DF9C4'; screen dmc_dma_during_read4/double_2007_read.nes '85CFD627|F018C287|440EF923|E52F41A5'
for t in dma_2007_write dma_4016_read read_write_2007; do screen dmc_dma_during_read4/$t.nes 'Passed|PASSED'; done
status sprdma_and_dmc_dma/sprdma_and_dmc_dma.nes; status sprdma_and_dmc_dma/sprdma_and_dmc_dma_512.nes
echo MMC3
for t in 1-clocking 2-details 3-A12_clocking 4-scanline_timing 5-MMC3 6-MMC3_alt; do status mmc3_test_2/rom_singles/$t.nes; done
echo "TOTAL: $ok pasan, $bad fallan"
