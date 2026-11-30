#include "vga_adapter.h"
#include "divmmc.h"

// Source of the most recent xm() read; consumed immediately after opcode fetch.
static int divmmc_last_fetch_source = 0; // 0=base RAM, 1=DivMMC, 2=VGA


// Адрес может превышать 0xFFFF
// (чтобы в каждой команде работы с регистрами не делать &= 0xFFFF)
u8 xm(unsigned addr)
{
   addr &= 0xFFFF;
   divmmc_last_fetch_source = 0;
   unsigned char vga_value;
   static unsigned divmmc_fetch_trace_count = 0;
   const bool divmmc_trace_addr =
       (addr >= 0x0070 && addr <= 0x0085) ||
       (addr >= 0x0100 && addr <= 0x0115) ||
       (addr >= 0x3400 && addr <= 0x3430);
   if (isa_vga_adapter_mem_read(addr, vga_value)) {
       divmmc_last_fetch_source = 2;
      if (divmmc_trace_addr && divmmc_fetch_trace_count < 512)
         printf("[DIVMMC] FETCH-TRACE ADDR=%04X SOURCE=VGA VALUE=%02X PC=%04X\n",
            addr, vga_value, cpu.pc & 0xFFFF), ++divmmc_fetch_trace_count;
      return vga_value;
   }
   if (divmmc_mem_read(addr, vga_value)) {
       divmmc_last_fetch_source = 1;
      if ((cpu.pc & 0xFFFF) >= 0x0B80 && (cpu.pc & 0xFFFF) <= 0x0D80 &&
          addr >= 0x3FE0 && addr <= 0x4013) {
         static unsigned divmmc_buffer_source_trace = 0;
         if (divmmc_buffer_source_trace < 128) {
            printf("[DIVMMC] BUFFER-READ SRC=DIVMMC PC=%04X ADDR=%04X VALUE=%02X BANKR=%p\\n",
               cpu.pc & 0xFFFF, addr, vga_value,
               (void*)bankr[(addr >> 14) & 3]);
            ++divmmc_buffer_source_trace;
         }
      }
      if (divmmc_trace_addr && divmmc_fetch_trace_count < 512)
         printf("[DIVMMC] FETCH-TRACE ADDR=%04X SOURCE=DIVMMC VALUE=%02X PC=%04X\n",
            addr, vga_value, cpu.pc & 0xFFFF), ++divmmc_fetch_trace_count;
      if ((cpu.pc & 0xFFFF) >= 0x0900 && (cpu.pc & 0xFFFF) <= 0x0BFF) {
         static unsigned divmmc_partition_window_reads = 0;
         if (divmmc_partition_window_reads < 384) {
            printf("[DIVMMC] PARTITION-WINDOW-READ n=%u PC=%04X ADDR=%04X VALUE=%02X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X \n",
               divmmc_partition_window_reads++, cpu.pc & 0xFFFF, addr,
               vga_value, cpu.a, cpu.f, cpu.bc & 0xFFFF, cpu.de & 0xFFFF,
               cpu.hl & 0xFFFF, cpu.sp & 0xFFFF);
         }
      }
      if ((cpu.pc & 0xFFFF) >= 0x0900 && (cpu.pc & 0xFFFF) <= 0x0BFF &&
          addr >= 0x3E00 && addr <= 0x3FFF) {
         static unsigned divmmc_partition_lookup_sram_reads = 0;
         if (divmmc_partition_lookup_sram_reads < 256) {
            printf("[DIVMMC] PARTITION-LOOKUP-READ SRC=DIVMMC n=%u PC=%04X ADDR=%04X VALUE=%02X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X BANKR=%p\n",
               divmmc_partition_lookup_sram_reads++, cpu.pc & 0xFFFF, addr,
               vga_value, cpu.a, cpu.f, cpu.bc & 0xFFFF, cpu.de & 0xFFFF,
               cpu.hl & 0xFFFF, cpu.sp & 0xFFFF,
               (void*)bankr[(addr >> 14) & 3]);
         }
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
   if((conf.mem_model == MM_ATM3) && (comp.pBF & 4) && ((addr & 0xF800) == 0))
   {
       unsigned idx = (addr >> 3) | ((addr & 7) << 8);
       return fontatm2[idx];
   }
   u8 *mapped_address = am_r(addr);
   const unsigned char mapped_value = *mapped_address;
   if ((cpu.pc & 0xFFFF) >= 0x0B80 && (cpu.pc & 0xFFFF) <= 0x0D80 &&
       addr >= 0x3FE0 && addr <= 0x4013) {
      static unsigned divmmc_buffer_base_trace = 0;
      if (divmmc_buffer_base_trace < 128) {
         printf("[DIVMMC] BUFFER-READ SRC=BASE-RAM PC=%04X ADDR=%04X VALUE=%02X BANKR=%p PHYS=%p\\n",
            cpu.pc & 0xFFFF, addr, mapped_value,
            (void*)bankr[(addr >> 14) & 3], (void*)mapped_address);
         ++divmmc_buffer_base_trace;
      }
   }
   if (divmmc_trace_addr && divmmc_fetch_trace_count < 512) {
      printf("[DIVMMC] FETCH-TRACE ADDR=%04X SOURCE=BASE-RAM VALUE=%02X PC=%04X BANKR=%p\n",
         addr, mapped_value, cpu.pc & 0xFFFF,
         (void*)bankr[(addr >> 14) & 3]);
      ++divmmc_fetch_trace_count;
   }
   if ((cpu.pc & 0xFFFF) >= 0x0900 && (cpu.pc & 0xFFFF) <= 0x0BFF &&
       addr >= 0x50D0 && addr <= 0x5110) {
      static unsigned divmmc_partition_lookup_atm_reads = 0;
      if (divmmc_partition_lookup_atm_reads < 128) {
         printf("[DIVMMC] PARTITION-LOOKUP-READ SRC=RAM n=%u PC=%04X ADDR=%04X VALUE=%02X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X BANKR=%p PHYS=%p\n",
            divmmc_partition_lookup_atm_reads++, cpu.pc & 0xFFFF, addr,
            mapped_value, cpu.a, cpu.f, cpu.bc & 0xFFFF, cpu.de & 0xFFFF,
            cpu.hl & 0xFFFF, cpu.sp & 0xFFFF,
            (void*)bankr[(addr >> 14) & 3], (void*)mapped_address);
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
   if (divmmc_mem_write(addr, val)) return;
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
   if((conf.mem_model == MM_ATM3) && (comp.pBF & 4) && ((addr & 0xF800) == 0))
   {
       unsigned idx = (addr >> 3) | ((addr & 7) << 8);
       fontatm2[idx] = val;
       update_screen();
       return;
   }
   unsigned char *a = bankw[(addr >> 14) & 3];
#ifndef TRASH_PAGE
   if (!a)
       return;
#endif
   a += (addr & (PAGE-1));
   if ((cpu.pc & 0xFFFF) >= 0x0900 && (cpu.pc & 0xFFFF) <= 0x0BFF &&
       addr >= 0x50D0 && addr <= 0x5110) {
      static unsigned divmmc_partition_lookup_atm_writes = 0;
      if (divmmc_partition_lookup_atm_writes < 128) {
         printf("[DIVMMC] PARTITION-LOOKUP-WRITE n=%u PC=%04X ADDR=%04X OLD=%02X NEW=%02X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X BANKW=%p PHYS=%p\n",
            divmmc_partition_lookup_atm_writes++, cpu.pc & 0xFFFF, addr,
            *a, val, cpu.a, cpu.f, cpu.bc & 0xFFFF, cpu.de & 0xFFFF,
            cpu.hl & 0xFFFF, cpu.sp & 0xFFFF,
            (void*)bankw[(addr >> 14) & 3], (void*)a);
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
   // Bounded trace of the ESXDOS RST 38 / DivMMC automap boundary.
   // Captures CPU state before and after the opcode fetch so we can
   // distinguish a real IRQ loop from incorrect ROM/RAM mapping.
   static unsigned divmmc_irq_boundary_trace = 0;
   const unsigned divmmc_trace_pc = cpu->pc & 0xFFFF;
   const bool divmmc_trace_boundary =
      (divmmc_trace_pc == 0x0038) ||
      (divmmc_trace_pc >= 0x1FF8 && divmmc_trace_pc <= 0x1FFF);
   if (divmmc_trace_boundary && divmmc_irq_boundary_trace < 160) {
      printf("[DIVMMC] IRQ-BOUNDARY PRE PC=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X BANKR=%p BANKW=%p\n",
         divmmc_trace_pc, cpu->a, cpu->f, cpu->bc & 0xFFFF,
         cpu->de & 0xFFFF, cpu->hl & 0xFFFF, cpu->sp & 0xFFFF,
         (void*)bankr[(divmmc_trace_pc >> 14) & 3],
         (void*)bankw[(divmmc_trace_pc >> 14) & 3]);
   }
   if ((conf.mem_model == MM_PENTAGON) &&
       ((comp.pEFF7 & (EFF7_CMOS | EFF7_4BPP)) == (EFF7_CMOS | EFF7_4BPP)))
       temp.offset_vscroll++;
   if ((conf.mem_model == MM_PENTAGON) &&
      ((comp.pEFF7 & (EFF7_384 | EFF7_4BPP)) == (EFF7_384 | EFF7_4BPP)))
       temp.offset_hscroll++;
   divmmc_m1_pre_fetch(cpu->pc);
   cpu->r_low++;
   cpu->t += 4;
   unsigned char opcode = xm(cpu->pc++);
    // Arm on the actual partition-lookup helper. Earlier PCs in this range
    // include the generic ESXDOS string printer and consume the trace budget
    // before the MBR/partition lookup code is reached.
    static bool divmmc_partition_code_trace_armed = false;
    static unsigned divmmc_partition_code_trace = 0;
    if (!divmmc_partition_code_trace_armed && divmmc_trace_pc == 0x0BB9) {
       divmmc_partition_code_trace_armed = true;
       printf("[DIVMMC] PARTITION-CODE-ARM PC=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X\n",
          divmmc_trace_pc, cpu->a, cpu->f, cpu->bc & 0xFFFF,
          cpu->de & 0xFFFF, cpu->hl & 0xFFFF, cpu->sp & 0xFFFF);
    }
    // Log the opcode already fetched above; do not perform a second memory read.
    if (divmmc_partition_code_trace_armed &&
        divmmc_partition_code_trace < 1024) {
       printf("[DIVMMC] PARTITION-CODE PC=%04X OP=%02X SRC=%s A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X B0R=%p B0W=%p B1R=%p B1W=%p B2R=%p B2W=%p B3R=%p B3W=%p\n",
          divmmc_trace_pc, opcode,
          divmmc_last_fetch_source == 1 ? "DIVMMC" :
             (divmmc_last_fetch_source == 2 ? "VGA" : "BASE-RAM"),
          cpu->a, cpu->f,
          cpu->bc & 0xFFFF, cpu->de & 0xFFFF, cpu->hl & 0xFFFF,
          cpu->sp & 0xFFFF,
          (void*)bankr[0], (void*)bankw[0],
          (void*)bankr[1], (void*)bankw[1],
          (void*)bankr[2], (void*)bankw[2],
          (void*)bankr[3], (void*)bankw[3]);
       ++divmmc_partition_code_trace;
    }

   if (divmmc_trace_boundary && divmmc_irq_boundary_trace < 160) {
      printf("[DIVMMC] IRQ-BOUNDARY POST PC=%04X OPCODE=%02X NEXT=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X\n",
         divmmc_trace_pc, opcode, cpu->pc & 0xFFFF, cpu->a, cpu->f,
         cpu->bc & 0xFFFF, cpu->de & 0xFFFF, cpu->hl & 0xFFFF,
         cpu->sp & 0xFFFF);
      ++divmmc_irq_boundary_trace;
   }
   divmmc_m1_post_fetch();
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
         handle_int(&cpu, cpu.IntVec()); // Начало обработки int (запись в стек адреса возврата и т.п.)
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
