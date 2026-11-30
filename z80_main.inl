#include "vga_adapter.h"
#include "divmmc.h"


// Àäðåñ ìîæåò ïðåâûøàòü 0xFFFF
// (÷òîáû â êàæäîé êîìàíäå ðàáîòû ñ ðåãèñòðàìè íå äåëàòü &= 0xFFFF)
u8 xm(unsigned addr)
{
   addr &= 0xFFFF;

   // Focused ESXDOS partition-loader trace. Capture CPU state while the ROM
   // executes the failure/partition-selection area around 09F0-0A00.
   if ((cpu.pc & 0xFFFF) >= 0x09E0 && (cpu.pc & 0xFFFF) <= 0x0A10) {
      static unsigned divmmc_partition_flow_trace = 0;
      if (divmmc_partition_flow_trace < 512) {
         printf("[DIVMMC] PARTITION-FLOW PC=%04X READ=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X\n",
            cpu.pc & 0xFFFF, addr, cpu.a, cpu.f,
            cpu.bc & 0xFFFF, cpu.de & 0xFFFF, cpu.hl & 0xFFFF,
            cpu.sp & 0xFFFF);
         ++divmmc_partition_flow_trace;
      }
   }

   unsigned char vga_value;
   if (isa_vga_adapter_mem_read(addr, vga_value)) return vga_value;
   if (divmmc_mem_read(addr, vga_value)) {
      // Capture data accesses made by ESXDOS partition-selection code.
      // Keep this counter separate from the broad MBR trace, which fills on
      // earlier buffer probes before the ROM inspects the loaded sector.
      if ((cpu.pc & 0xFFFF) >= 0x0900 && (cpu.pc & 0xFFFF) <= 0x0BFF &&
          addr >= 0x3E00 && addr <= 0x3FFF) {
         static unsigned divmmc_partition_lookup_sram_reads = 0;
         if (divmmc_partition_lookup_sram_reads < 512) {
            printf("[DIVMMC] PARTITION-LOOKUP-READ SRC=DIVMMC n=%u PC=%04X ADDR=%04X VALUE=%02X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X BANKR=%p\n",
               divmmc_partition_lookup_sram_reads++, cpu.pc & 0xFFFF, addr,
               vga_value, cpu.a, cpu.f, cpu.bc & 0xFFFF, cpu.de & 0xFFFF,
               cpu.hl & 0xFFFF, cpu.sp & 0xFFFF,
               (void*)bankr[(addr >> 14) & 3]);
         }
      }
      // Trace every DivMMC read from the complete MBR staging window.
      // This reveals whether ESXDOS actually inspects the sector it just loaded.
      if (addr >= 0x3E00 && addr <= 0x3FFF) {
         static unsigned divmmc_mbr_buffer_read_count = 0;
         if (divmmc_mbr_buffer_read_count < 1024) {
            printf("[DIVMMC] MBR-BUFFER-READ n=%u ADDR=%04X VALUE=%02X PC=%04X BANKR=%p\n",
               divmmc_mbr_buffer_read_count, addr, vga_value,
               cpu.pc & 0xFFFF, (void*)bankr[(addr >> 14) & 3]);
            ++divmmc_mbr_buffer_read_count;
         }
      }
      if ((addr >= 0x3AC0 && addr <= 0x3AC1) ||
          (addr >= 0x3DF4 && addr <= 0x3DFF) ||

          (addr >= 0x3FBE && addr <= 0x3FCD)) {
         static unsigned target_read_count = 0;
         if (target_read_count < 512) {
            printf("[DIVMMC] TARGET-READ ADDR=%04X VALUE=%02X SRC=DIVMMC PC=%04X\n", addr, vga_value, cpu.pc & 0xFFFF);
            ++target_read_count;
         }
      }
      if (addr == 0x0111 || addr == 0x0112) {
         printf("[DIVMMC] BOOT-CALLBYTE ADDR=%04X VALUE=%02X\n", addr, vga_value);
      }
      return vga_value;
   }

#ifdef MOD_GSZ80
   if (temp.gsdmaon && ((addr & 0xc000)==0) && (bankr[0] >= ROM_BASE_M))
    {
     u8 tmp = GSRAM_M[(temp.gsdmaaddr-1) & 0x1FFFFF];
     temp.gsdmaaddr++;
     temp.gsdmaaddr &= 0x1FFFFF;
     z80gs::flush_gs_z80();
     return tmp;
    }
#endif

   if((conf.mem_model == MM_ATM3) && (comp.pBF & 4) && ((addr & 0xF800) == 0)) // Ðàçðåøåíà ðàáîòà ñ ÎÇÓ øðèôòà äëÿ ATM3
   {
       unsigned idx = (addr >> 3) | ((addr & 7) << 8);
       return fontatm2[idx];
   }

   u8 *mapped_address = am_r(addr);
   const unsigned char mapped_value = *mapped_address;

   // Capture ATM-RAM data accesses made by the ESXDOS partition-selection
   // routines, independently of the broad 5000-5FFF trace (mostly stack).
   if ((cpu.pc & 0xFFFF) >= 0x0900 && (cpu.pc & 0xFFFF) <= 0x0BFF &&
       addr >= 0x5000 && addr <= 0x5FFF) {
      static unsigned divmmc_partition_lookup_atm_reads = 0;
      if (divmmc_partition_lookup_atm_reads < 512) {
         printf("[DIVMMC] PARTITION-LOOKUP-READ SRC=ATM n=%u PC=%04X ADDR=%04X VALUE=%02X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X BANKR=%p PHYS=%p\n",
            divmmc_partition_lookup_atm_reads++, cpu.pc & 0xFFFF, addr,
            mapped_value, cpu.a, cpu.f, cpu.bc & 0xFFFF, cpu.de & 0xFFFF,
            cpu.hl & 0xFFFF, cpu.sp & 0xFFFF,
            (void*)bankr[(addr >> 14) & 3], (void*)mapped_address);
      }
   }

   // Focus only on the ESXDOS scan buffer observed at 50E0-50F7.
   // Keep this counter independent from the broad 5000-5FFF trace, which
   // is consumed earlier by stack accesses around 5E00.
   if (addr >= 0x50D0 && addr <= 0x5110) {
      static unsigned divmmc_esxdos_scan_read_count = 0;
      if (divmmc_esxdos_scan_read_count < 256) {
         printf("[DIVMMC] ESXDOS-SCAN-READ n=%u ADDR=%04X VALUE=%02X PC=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X BANKR=%p PHYS=%p\n",
            divmmc_esxdos_scan_read_count, addr, mapped_value,
            cpu.pc & 0xFFFF, cpu.a, cpu.f, cpu.bc & 0xFFFF,
            cpu.de & 0xFFFF, cpu.hl & 0xFFFF,
            (void*)bankr[(addr >> 14) & 3], (void*)mapped_address);
         ++divmmc_esxdos_scan_read_count;
      }
   }

   // Trace the RAM bytes consumed by the ESXDOS routine called at 0B03.
   // The previous trace showed HL advancing through 50xx, but did not expose
   // the actual byte returned by the memory subsystem.
   if (addr >= 0x5000 && addr <= 0x5FFF) {
      static unsigned divmmc_partition_data_read_count = 0;
      if (divmmc_partition_data_read_count < 256) {
         printf("[DIVMMC] PARTITION-DATA-READ n=%u ADDR=%04X VALUE=%02X PC=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X BANKR=%p PHYS=%p\n",
            divmmc_partition_data_read_count, addr, mapped_value,
            cpu.pc & 0xFFFF, cpu.a, cpu.f, cpu.bc & 0xFFFF,
            cpu.de & 0xFFFF, cpu.hl & 0xFFFF,
            (void*)bankr[(addr >> 14) & 3], (void*)mapped_address);
         ++divmmc_partition_data_read_count;
      }
   }
   if ((addr >= 0x3AC0 && addr <= 0x3AC1) ||
       (addr >= 0x3DF4 && addr <= 0x3DFF) ||

       (addr >= 0x3FBE && addr <= 0x3FCD)) {
      static unsigned target_read_count = 0;
      if (target_read_count < 512) {
         printf("[DIVMMC] TARGET-READ ADDR=%04X VALUE=%02X SRC=ATM BANKR=%p PHYS=%p\n",
            addr, mapped_value, (void*)bankr[(addr >> 14) & 3], (void*)mapped_address);
         ++target_read_count;
      }
   }
   if (conf.mem_model == MM_ATM710 && (addr == 0x5DFE || addr == 0x5DFF)) {
      static unsigned divmmc_stack_read_trace_count = 0;
      if (divmmc_stack_read_trace_count < 32) {
         unsigned slot = (addr >> 14) & 3;
         printf("[DIVMMC] STACK-READ ADDR=%04X VALUE=%02X BANKR=%p PHYS=%p SLOT=%u\n",
            addr, mapped_value, (void*)bankr[slot], (void*)mapped_address, slot);
         ++divmmc_stack_read_trace_count;
      }
   }
   if (addr >= 0xFEC8 && addr <= 0xFEFF) {
      static unsigned divmmc_ram_fetch_trace_count = 0;
      if (divmmc_ram_fetch_trace_count < 64) {
         printf("[DIVMMC] RAM-FETCH ADDR=%04X VALUE=%02X BANK3=%p PHYS=%p\n",
            addr, mapped_value, (void*)bankr[3], (void*)mapped_address);
         ++divmmc_ram_fetch_trace_count;
      }
   }
   if (addr >= 0x0900 && addr <= 0x0A00) {
      static unsigned divmmc_rom_flow_read_count = 0;
      if (divmmc_rom_flow_read_count < 256) {
         printf("[DIVMMC] ROM-FLOW-MEM-READ ADDR=%04X VALUE=%02X PC=%04X BANKR=%p\n",
            addr, mapped_value, cpu.pc & 0xFFFF,
            (void*)bankr[(addr >> 14) & 3]);
         ++divmmc_rom_flow_read_count;
      }
   }
   return mapped_value;
}

// Àäðåñ ìîæåò ïðåâûøàòü 0xFFFF
// (÷òîáû â êàæäîé êîìàíäå ðàáîòû ñ ðåãèñòðàìè íå äåëàòü &= 0xFFFF)
unsigned char rm(unsigned addr)
{
   addr &= 0xFFFF;

#ifdef Z80_DBG
   unsigned char *membit = membits + (addr & 0xFFFF);
   *membit |= MEMBITS_R;
   dbgbreak |= (*membit & MEMBITS_BPR);
   cpu.dbgbreak |= (*membit & MEMBITS_BPR);
#endif

   return xm(addr);
}

// Àäðåñ ìîæåò ïðåâûøàòü 0xFFFF
// (÷òîáû â êàæäîé êîìàíäå ðàáîòû ñ ðåãèñòðàìè íå äåëàòü &= 0xFFFF)
void wm(unsigned addr, unsigned char val)
{
   addr &= 0xFFFF;

#ifdef Z80_DBG
   unsigned char *membit = membits + (addr & 0xFFFF);
   *membit |= MEMBITS_W;
   dbgbreak |= (*membit & MEMBITS_BPW);
   cpu.dbgbreak |= (*membit & MEMBITS_BPW);
#endif

   if (isa_vga_adapter_mem_write(addr, val)) return;
   if (divmmc_mem_write(addr, val)) {
      if ((addr >= 0x3AC0 && addr <= 0x3AC1) ||
          (addr >= 0x3DF4 && addr <= 0x3DFF) ||

          (addr >= 0x3FBE && addr <= 0x3FCD)) {
         static unsigned target_write_count = 0;
         if (target_write_count < 512) {
            printf("[DIVMMC] TARGET-WRITE ADDR=%04X VALUE=%02X DST=DIVMMC PC=%04X\n", addr, val, cpu.pc & 0xFFFF);
            ++target_write_count;
         }
      }
      return;
   }

#ifdef MOD_GSZ80
   if (temp.gsdmaon && ((addr & 0xc000)==0) && (bankr[0] >= ROM_BASE_M))
    {
     GSRAM_M[temp.gsdmaaddr] = val;
     temp.gsdmaaddr++;
     temp.gsdmaaddr &= 0x1FFFFF;
     z80gs::flush_gs_z80();
    }
#endif

#ifdef MOD_VID_VD
   if (comp.vdbase && (unsigned)((addr & 0xFFFF) - 0x4000) < 0x1800)
   {
       comp.vdbase[addr & 0x1FFF] = val;
       return;
   }
#endif

   if((conf.mem_model == MM_ATM3) && (comp.pBF & 4) && ((addr & 0xF800) == 0)) // Ðàçðåøåíà çàãðóçêà øðèôòà äëÿ ATM3
   {
       unsigned idx = (addr >> 3) | ((addr & 7) << 8);
       fontatm2[idx] = val;
       update_screen();
       return;
   }

   if (addr >= 0x5000 && addr <= 0x5FFF) {
      static unsigned divmmc_partition_data_write_count = 0;
      if (divmmc_partition_data_write_count < 256) {
         printf("[DIVMMC] PARTITION-DATA-WRITE n=%u ADDR=%04X VALUE=%02X PC=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X BANKW=%p\n",
            divmmc_partition_data_write_count, addr, val,
            cpu.pc & 0xFFFF, cpu.a, cpu.f, cpu.bc & 0xFFFF,
            cpu.de & 0xFFFF, cpu.hl & 0xFFFF,
            (void*)bankw[(addr >> 14) & 3]);
         ++divmmc_partition_data_write_count;
      }
   }

   if (addr >= 0x50D0 && addr <= 0x5110) {
      static unsigned divmmc_esxdos_scan_write_count = 0;
      if (divmmc_esxdos_scan_write_count < 256) {
         printf("[DIVMMC] ESXDOS-SCAN-WRITE n=%u ADDR=%04X VALUE=%02X PC=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X BANKW=%p\n",
            divmmc_esxdos_scan_write_count, addr, val,
            cpu.pc & 0xFFFF, cpu.a, cpu.f, cpu.bc & 0xFFFF,
            cpu.de & 0xFFFF, cpu.hl & 0xFFFF,
            (void*)bankw[(addr >> 14) & 3]);
         ++divmmc_esxdos_scan_write_count;
      }
   }

   unsigned char *a = bankw[(addr >> 14) & 3];
#ifndef TRASH_PAGE
   if (!a)
       return;
#endif
   if (addr >= 0x3E00 && addr <= 0x3FFF &&
       (cpu.pc & 0xFFFF) >= 0x1F00 && (cpu.pc & 0xFFFF) <= 0x1FFF) {
      static unsigned divmmc_mbr_fallback_write_count = 0;
      if (divmmc_mbr_fallback_write_count < 1024) {
         printf("[DIVMMC] MBR-BUFFER-ATM-WRITE n=%u ADDR=%04X VALUE=%02X PC=%04X BANKW=%p DIVMMC_DST=REJECTED\n",
            divmmc_mbr_fallback_write_count, addr, val,
            cpu.pc & 0xFFFF, (void*)bankw[(addr >> 14) & 3]);
         ++divmmc_mbr_fallback_write_count;
      }
   }
   a += (addr & (PAGE-1));
   // Trace the MBR buffer populated by the DivMMC SD read. The boot sector
   // is normally transferred to 0000:7C00 by the ROM's sector-read routine.
   if (addr >= 0x7C00 && addr <= 0x7DFF &&
       (cpu.pc & 0xFFFF) >= 0x1F00 && (cpu.pc & 0xFFFF) <= 0x1FFF) {
      static unsigned divmmc_mbr_write_trace = 0;
      if (divmmc_mbr_write_trace < 512) {
         printf("[DIVMMC] MBR-WRITE n=%u ADDR=%04X VALUE=%02X PC=%04X BANKW=%p PHYS=%p\n",
            divmmc_mbr_write_trace, addr, val, cpu.pc & 0xFFFF,
            (void*)bankw[(addr >> 14) & 3], (void*)a);
         ++divmmc_mbr_write_trace;
      }
   }
   if ((addr >= 0x3AC0 && addr <= 0x3AC1) ||
       (addr >= 0x3DF4 && addr <= 0x3DFF) ||

       (addr >= 0x3FBE && addr <= 0x3FCD)) {
      static unsigned target_write_count = 0;
      if (target_write_count < 512) {
         printf("[DIVMMC] TARGET-WRITE ADDR=%04X VALUE=%02X DST=ATM BANKW=%p PHYS=%p\n",
            addr, val, (void*)bankw[(addr >> 14) & 3], (void*)a);
         ++target_write_count;
      }
   }
   if (conf.mem_model == MM_ATM710 && (addr == 0x5DFE || addr == 0x5DFF)) {
      static unsigned divmmc_stack_write_trace_count = 0;
      if (divmmc_stack_write_trace_count < 32) {
         unsigned slot = (addr >> 14) & 3;
         printf("[DIVMMC] STACK-WRITE ADDR=%04X VALUE=%02X BANKW=%p PHYS=%p SLOT=%u\n",
            addr, val, (void*)bankw[slot], (void*)a, slot);
         ++divmmc_stack_write_trace_count;
      }
   }
   if ((unsigned)(a - temp.base_2) < 0x1B00)
   {
      if (*a == val)
          return;
      update_screen();
   }
   *a = val;
}

Z80INLINE unsigned char m1_cycle(Z80 *cpu)
{
   if ((conf.mem_model == MM_PENTAGON) &&
       ((comp.pEFF7 & (EFF7_CMOS | EFF7_4BPP)) == (EFF7_CMOS | EFF7_4BPP)))
       temp.offset_vscroll++;
   if ((conf.mem_model == MM_PENTAGON) &&
      ((comp.pEFF7 & (EFF7_384 | EFF7_4BPP)) == (EFF7_384 | EFF7_4BPP)))
       temp.offset_hscroll++;
   // DivMMC automapping is tied to Z80 M1 opcode fetches. This local
   // m1_cycle() is used by both the fast and debug execution cores.
   divmmc_m1_pre_fetch(cpu->pc);
   // EPM3256 updates mapcond/automap on the falling edge of MREQ while
   // M1 is active. Publish the new mapping before resolving this opcode
   // read; applying it after xm() delays every transition by one M1 cycle.
   divmmc_m1_post_fetch();
   cpu->r_low++;// = (cpu->r & 0x80) + ((cpu->r+1) & 0x7F);
   cpu->t += 4;
   unsigned fetch_pc = cpu->pc & 0xFFFF;
   unsigned char opcode = xm(cpu->pc++);
   if (conf.mem_model == MM_ATM710 && fetch_pc >= 0x0100 && fetch_pc <= 0x0110) {
       static unsigned divmmc_m1_trace_count = 0;
       if (divmmc_m1_trace_count < 160) {
           printf("[DIVMMC] M1 PC=%04X OP=%02X NEXT=%04X AF=%04X BC=%04X\n",
               fetch_pc, opcode, cpu->pc & 0xFFFF, cpu->af, cpu->bc);
           ++divmmc_m1_trace_count;
       }
   }
   // Trace the ROM routine reached immediately after the initial CALL.
   if (conf.mem_model == MM_ATM710 && fetch_pc >= 0x00D0 && fetch_pc <= 0x0100) {
       static unsigned divmmc_rom_routine_trace_count = 0;
       if (divmmc_rom_routine_trace_count < 96) {
           printf("[DIVMMC] M1-ROM-ROUTINE PC=%04X OP=%02X NEXT=%04X SP=%04X AF=%04X BC=%04X DE=%04X HL=%04X\n",
               fetch_pc, opcode, cpu->pc & 0xFFFF, cpu->sp, cpu->af, cpu->bc, cpu->de, cpu->hl);
           ++divmmc_rom_routine_trace_count;
       }
   }
   // The initial ROM delay loop occupies 0107-010F. Trace its final
   // iterations and the first instructions after it, independently of
   // the bounded startup-loop trace above.
   if (conf.mem_model == MM_ATM710 && fetch_pc == 0x0107 &&
       (cpu->bc == 0x2A05 || cpu->bc == 0x0100 ||
        cpu->bc == 0x0001 || cpu->bc == 0x0000)) {
       printf("[DIVMMC] M1-LOOP-MILESTONE CPU=%p PC=%04X OP=%02X NEXT=%04X AF=%04X BC=%04X\n",
           (void*)cpu, fetch_pc, opcode, cpu->pc & 0xFFFF, cpu->af, cpu->bc);
   }
   if (conf.mem_model == MM_ATM710 && fetch_pc > 0x010F) {
       static unsigned divmmc_post_loop_trace_count = 0;
       if (divmmc_post_loop_trace_count < 64) {
           printf("[DIVMMC] M1-POST-LOOP CPU=%p PC=%04X OP=%02X NEXT=%04X AF=%04X BC=%04X\n",
               (void*)cpu, fetch_pc, opcode, cpu->pc & 0xFFFF, cpu->af, cpu->bc);
           ++divmmc_post_loop_trace_count;
       }
   }
   if (conf.mem_model == MM_ATM710 &&
       ((fetch_pc >= 0x0070 && fetch_pc <= 0x0085) ||
        (fetch_pc >= 0x3400 && fetch_pc <= 0x3450) ||
        (fetch_pc >= 0x3AC0 && fetch_pc <= 0x3AC2) ||
        (fetch_pc >= 0x3DF4 && fetch_pc <= 0x3DFF))) {
       static unsigned divmmc_target_m1_trace_count = 0;
       if (divmmc_target_m1_trace_count < 2048) {
           printf("[DIVMMC] TARGET-M1 PC=%04X OP=%02X NEXT=%04X SP=%04X AF=%04X BC=%04X DE=%04X HL=%04X\n",
               fetch_pc, opcode, cpu->pc & 0xFFFF, cpu->sp, cpu->af, cpu->bc, cpu->de, cpu->hl);
           divmmc_debug_trace_state(fetch_pc);
           ++divmmc_target_m1_trace_count;
       }
   }
   return opcode;
}

//#include "z80/cmd.cpp"

void Z80FAST step()
{
   if (comp.flags & CF_SETDOSROM)
   {
      if (cpu.pch == 0x3D)
      {
           comp.flags |= CF_TRDOS;
           set_banks();
      }
   }
   else if (comp.flags & CF_LEAVEDOSADR)
   {
      if (cpu.pch & 0xC0) // PC > 3FFF closes TR-DOS
      {
         close_dos: comp.flags &= ~CF_TRDOS;
         set_banks();
      }
      if (conf.trdos_traps)
          comp.wd.trdos_traps();
   }
   else if (comp.flags & CF_LEAVEDOSRAM)
   {
      // executing RAM closes TR-DOS
      if (bankr[(cpu.pc >> 14) & 3] < RAM_BASE_M+PAGE*MAX_RAM_PAGES)
          goto close_dos;
      if (conf.trdos_traps)
          comp.wd.trdos_traps();
   }

   if (conf.tape_traps && (cpu.pc & 0xFFFF) == 0x056B)
       tape_traps();

   if (!comp.tape.stopped && !conf.sound.enabled)
       fast_tape();

//todo if(comp.turbo)cpu.t-=tbias[cpu.dt]
   if (cpu.pch & temp.evenM1_C0)
       cpu.t += (cpu.t & 1);
//~todo
//[vv]   unsigned oldt=cpu.t; //0.37
   unsigned instruction_pc = cpu.pc & 0xFFFF;
   unsigned char opcode = m1_cycle(&cpu);
   (normal_opcode[opcode])(&cpu);
   if (conf.mem_model == MM_ATM710 && instruction_pc == 0x0110 && opcode == 0xCD) {
       printf("[DIVMMC] BOOT-CALL-STATE TARGET=%04X SP=%04X RETURN=0113 STACK_LO=%02X STACK_HI=%02X\n",
           cpu.pc & 0xFFFF, cpu.sp & 0xFFFF,
           rm(cpu.sp), rm((cpu.sp + 1) & 0xFFFF));
   }

/* [vv]
//todo if(comp.turbo)cpu.t-=tbias[cpu.t-oldt]
   if( ((conf.mem_model == MM_PENTAGON) && ((comp.pEFF7 & EFF7_GIGASCREEN)==0)) ||
       ((conf.mem_model == MM_ATM710) && (comp.pFF77 & 8)))
       cpu.t -= (cpu.t-oldt) >> 1; //0.37
//~todo
*/
#ifdef Z80_DBG
   if ((comp.flags & CF_PROFROM) && ((membits[0x100] | membits[0x104] | membits[0x108] | membits[0x10C]) & MEMBITS_R))
   {
      if (membits[0x100] & MEMBITS_R)
          set_scorp_profrom(0);
      if (membits[0x104] & MEMBITS_R)
          set_scorp_profrom(1);
      if (membits[0x108] & MEMBITS_R)
          set_scorp_profrom(2);
      if (membits[0x10C] & MEMBITS_R)
          set_scorp_profrom(3);
   }
#endif
}

void z80loop()
{
   cpu.haltpos = 0;

   cpu.int_pend = true;
   // INT check separated from main Z80 loop to improve emulation speed
   while (cpu.t < conf.intlen)
   {
      if(conf.mem_model == MM_ATM3 && nmi_pending)
      {
          nmi_pending = 0;
          cpu.nmi_in_progress = true;
          set_banks();
          m_nmi(RM_NOCHANGE);
          continue;
      }

      if (cpu.int_pend && cpu.iff1 && cpu.t != cpu.eipos && // int enabled in CPU not issued after EI
           !((conf.mem_model == MM_ATM710 || conf.mem_model == MM_ATM3) && !(comp.pFF77 & 0x20))) // int enabled by ATM hardware
      {
         handle_int(&cpu, cpu.IntVec()); // Íà÷àëî îáðàáîòêè int (çàïèñü â ñòåê àäðåñà âîçâðàòà è ò.ï.)
      }
#ifdef Z80_DBG
      debug_events(&cpu);
#endif
      step();

      if (!cpu.int_pend)
          break;
/*
      if (cpu.halted)
          break;
*/
   }
   cpu.int_pend = false;
   cpu.eipos = -1U;

   while (cpu.t < conf.frame)
   {
#ifdef Z80_DBG
      debug_events(&cpu);
#endif
/*
      if (cpu.halted)
      {
         //cpu.t += 4, cpu.r = (cpu.r & 0x80) + ((cpu.r+1) & 0x7F); continue;
         unsigned st = (conf.frame-cpu.t-1)/4+1;
         cpu.t += 4*st;
         cpu.r_low += st;
         break;
      }
*/
      step();

      if(comp.pBE)
      {
          if(comp.pBE == 1)
          {
              cpu.nmi_in_progress = false;
              set_banks();
          }
          comp.pBE--;
      }

      if(nmi_pending)
      {
         if((conf.mem_model == MM_PROFSCORP || conf.mem_model == MM_SCORP))
         {
             nmi_pending--;
             if(cpu.pc >= 0x4000)
             {
    //             printf("pc=%x\n", cpu.pc);
                 ::m_nmi(RM_DOS);
                 nmi_pending = 0;
             }
         }
      }
   }
}
