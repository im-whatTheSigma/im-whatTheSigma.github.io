/* ==== base64_value @ 00103359 ==== */

int base64_value(byte param_1)

{
  int iVar1;
  
  if (0x39 < param_1) {
    if (0x5a < param_1) {
      iVar1 = -1;
      if ((byte)(param_1 + 0x9f) < 0x1a) {
        iVar1 = param_1 - 0x47;
      }
      return iVar1;
    }
    iVar1 = param_1 - 0x41;
    if (param_1 < 0x41) {
      iVar1 = -1;
    }
    return iVar1;
  }
  if (param_1 < 0x30) {
    iVar1 = 0x3e;
    if (param_1 != 0x2b) {
      iVar1 = 0x3f;
      if (param_1 != 0x2f) {
        iVar1 = -1;
      }
      return iVar1;
    }
  }
  else {
    iVar1 = param_1 + 4;
  }
  return iVar1;
}



/* ==== arena_malloc @ 001033b9 ==== */

ulong * arena_malloc(ulong param_1)

{
  long lVar1;
  long *plVar2;
  ulong uVar3;
  ulong uVar4;
  ulong *puVar5;
  
  plVar2 = active_expat_arena;
  puVar5 = (ulong *)0x0;
  if (active_expat_arena != (long *)0x0) {
    if ((ulong)active_expat_arena[2] < 0xfffffffffffffff1) {
      uVar3 = active_expat_arena[2] + 0xfU & 0xfffffffffffffff0;
      if ((ulong)active_expat_arena[1] < uVar3) {
        puVar5 = (ulong *)0x0;
      }
      else {
        uVar4 = active_expat_arena[1] - uVar3;
        if (uVar4 < 0x20) {
          puVar5 = (ulong *)0x0;
        }
        else {
          if (param_1 == 0) {
            param_1 = 1;
          }
          if (uVar4 - 0x20 < param_1) {
            puVar5 = (ulong *)0x0;
          }
          else {
            lVar1 = *active_expat_arena;
            *(ulong *)(uVar3 + lVar1) = param_1;
            plVar2[2] = param_1 + 0x20 + uVar3;
            puVar5 = (ulong *)(uVar3 + lVar1) + 4;
          }
        }
      }
    }
    else {
      puVar5 = (ulong *)0x0;
    }
  }
  return puVar5;
}



/* ==== arena_free @ 00103434 ==== */

void arena_free(void)

{
  return;
}



/* ==== write_all @ 00103435 ==== */

undefined8 write_all(int param_1,void *param_2,size_t param_3)

{
  int *piVar1;
  ssize_t sVar2;
  
  while( true ) {
    while( true ) {
      if (param_3 == 0) {
        return 0;
      }
      sVar2 = write(param_1,param_2,param_3);
      if (-1 < sVar2) break;
      piVar1 = __errno_location();
      if (*piVar1 != 4) {
        return 0xffffffff;
      }
    }
    if (sVar2 == 0) break;
    param_2 = (void *)((long)param_2 + sVar2);
    param_3 = param_3 - sVar2;
  }
  return 0xffffffff;
}



/* ==== send_frame @ 001034a1 ==== */

undefined8 send_frame(ulong param_1,undefined8 param_2,ulong param_3)

{
  uint uVar1;
  int iVar2;
  undefined8 uVar3;
  long in_FS_OFFSET;
  uint local_34;
  long local_30;
  
  local_30 = *(long *)(in_FS_OFFSET + 0x28);
  if (param_3 >> 0x20 == 0) {
    uVar1 = (uint)param_3;
    local_34 = uVar1 >> 0x18 | (uVar1 & 0xff0000) >> 8 | (uVar1 & 0xff00) << 8 | uVar1 << 0x18;
    iVar2 = write_all(param_1,&local_34,4);
    if (iVar2 == 0) {
      uVar3 = write_all(param_1 & 0xffffffff,param_2,param_3);
    }
    else {
      uVar3 = 0xffffffff;
    }
  }
  else {
    uVar3 = 0xffffffff;
  }
  if (local_30 == *(long *)(in_FS_OFFSET + 0x28)) {
    return uVar3;
  }
                    /* WARNING: Subroutine does not return */
  __stack_chk_fail();
}



/* ==== send_status @ 00103523 ==== */

undefined8 send_status(undefined4 param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  uint uVar1;
  undefined8 uVar2;
  long in_FS_OFFSET;
  undefined1 local_328 [776];
  long local_20;
  
  local_20 = *(long *)(in_FS_OFFSET + 0x28);
  uVar1 = __snprintf_chk(local_328,0x300,1,0x300,
                         "<response request=\"%s\"><status>%s</status><message>%s</message></response>"
                         ,param_2,param_3,param_4);
  if (uVar1 < 0x300) {
    uVar2 = send_frame(param_1,local_328,(long)(int)uVar1);
  }
  else {
    uVar2 = 0xffffffff;
  }
  if (local_20 == *(long *)(in_FS_OFFSET + 0x28)) {
    return uVar2;
  }
                    /* WARNING: Subroutine does not return */
  __stack_chk_fail();
}



/* ==== complete_reject @ 001035a4 ==== */

void complete_reject(long param_1,undefined4 param_2)

{
  send_status(param_2,param_1 + 0x220,&DAT_001211fe,"Certificate fingerprint is not registered");
  return;
}



/* ==== read_all @ 001035c9 ==== */

undefined8 read_all(int param_1,void *param_2,size_t param_3)

{
  int *piVar1;
  ssize_t sVar2;
  
  while( true ) {
    while( true ) {
      if (param_3 == 0) {
        return 0;
      }
      sVar2 = read(param_1,param_2,param_3);
      if (-1 < sVar2) break;
      piVar1 = __errno_location();
      if (*piVar1 != 4) {
        return 0xffffffff;
      }
    }
    if (sVar2 == 0) break;
    param_2 = (void *)((long)param_2 + sVar2);
    param_3 = param_3 - sVar2;
  }
  return 0xffffffff;
}



/* ==== parse_port @ 00103635 ==== */

ulong parse_port(void)

{
  char *__nptr;
  ulong uVar1;
  ulong uVar2;
  long in_FS_OFFSET;
  char *local_28;
  long local_20;
  
  local_20 = *(long *)(in_FS_OFFSET + 0x28);
  __nptr = getenv("ORDERD_PORT");
  if (__nptr == (char *)0x0) {
    uVar1 = 9000;
  }
  else {
    uVar1 = 9000;
    if (*__nptr != '\0') {
      local_28 = (char *)0x0;
      uVar2 = strtol(__nptr,&local_28,10);
      if (local_28 == __nptr) {
        uVar1 = 0xffffffff;
      }
      else if (*local_28 == '\0') {
        uVar1 = uVar2 & 0xffffffff;
        if (0xfffe < uVar2 - 1) {
          uVar1 = 0xffffffff;
        }
      }
      else {
        uVar1 = 0xffffffff;
      }
    }
  }
  if (local_20 == *(long *)(in_FS_OFFSET + 0x28)) {
    return uVar1;
  }
                    /* WARNING: Subroutine does not return */
  __stack_chk_fail();
}



/* ==== stop_invalid @ 001036d5 ==== */

void stop_invalid(undefined8 *param_1)

{
  *(undefined4 *)((long)param_1 + 0x8c) = 1;
  XML_StopParser(*param_1,0);
  return;
}



/* ==== processing_instruction @ 001036f2 ==== */

void processing_instruction(void)

{
  stop_invalid();
  return;
}



/* ==== external_entity @ 001036fd ==== */

undefined8 external_entity(undefined8 *param_1)

{
  stop_invalid(*param_1);
  return 0;
}



/* ==== end_element @ 0010371b ==== */

void end_element(long param_1,char *param_2)

{
  int iVar1;
  
  if (*(int *)(param_1 + 0x8c) == 0) {
    if (*(int *)(param_1 + 0x70) < 1) {
      stop_invalid(param_1);
    }
    else {
      *(int *)(param_1 + 0x70) = *(int *)(param_1 + 0x70) + -1;
      iVar1 = strcmp(param_2,"certificate");
      if (iVar1 == 0) {
        if (*(long *)(param_1 + 0x20) != 0) {
          stop_invalid(param_1);
          return;
        }
        *(undefined4 *)(param_1 + 0x84) = 0;
      }
      *(undefined4 *)(param_1 + 0x2c) = 0;
    }
  }
  return;
}



/* ==== start_element @ 00103782 ==== */

void start_element(long param_1,char *param_2,long *param_3)

{
  int iVar1;
  char *__s1;
  int iVar2;
  
  if (*(int *)(param_1 + 0x8c) != 0) {
    return;
  }
  iVar1 = *(int *)(param_1 + 0x70);
  if (iVar1 == 0) {
    if (((*(int *)(param_1 + 0x74) != 0) || (iVar2 = strcmp(param_2,"order"), iVar2 != 0)) ||
       ((param_3 != (long *)0x0 && (*param_3 != 0)))) {
      stop_invalid(param_1);
      return;
    }
    *(undefined4 *)(param_1 + 0x74) = 1;
  }
  else {
    if (iVar1 != 1) {
LAB_001037f9:
      stop_invalid(param_1);
      return;
    }
    iVar2 = strcmp(param_2,"mode");
    if (iVar2 == 0) {
      if (((*(int *)(param_1 + 0x88) != 0) || (*(int *)(param_1 + 0x78) != 0)) ||
         ((param_3 != (long *)0x0 && (*param_3 != 0)))) {
        stop_invalid(param_1);
        return;
      }
      *(undefined4 *)(param_1 + 0x78) = 1;
      *(undefined4 *)(param_1 + 0x88) = 1;
      *(undefined4 *)(param_1 + 0x2c) = 1;
      *(undefined8 *)(param_1 + 0x40) = 0;
    }
    else {
      iVar2 = strcmp(param_2,"sku");
      if (iVar2 == 0) {
        if (((*(int *)(param_1 + 0x88) != 1) || (*(int *)(param_1 + 0x7c) != 0)) ||
           ((param_3 != (long *)0x0 && (*param_3 != 0)))) {
          stop_invalid(param_1);
          return;
        }
        *(undefined4 *)(param_1 + 0x7c) = 1;
        *(undefined4 *)(param_1 + 0x88) = 2;
        *(undefined4 *)(param_1 + 0x2c) = 2;
        *(undefined8 *)(param_1 + 0x68) = 0;
      }
      else {
        iVar2 = strcmp(param_2,"certificate");
        if (iVar2 != 0) goto LAB_001037f9;
        if (((((param_3 == (long *)0x0) || ((char *)*param_3 == (char *)0x0)) ||
             (__s1 = (char *)param_3[1], __s1 == (char *)0x0)) ||
            ((param_3[2] != 0 || (iVar2 = strcmp((char *)*param_3,"encoding"), iVar2 != 0)))) ||
           ((iVar2 = strcmp(__s1,"base64"), *(int *)(param_1 + 0x88) != 2 ||
            ((iVar2 != 0 || (*(int *)(param_1 + 0x80) != 0)))))) {
          stop_invalid(param_1);
          return;
        }
        *(undefined4 *)(param_1 + 0x80) = 1;
        *(undefined4 *)(param_1 + 0x88) = 3;
        *(undefined4 *)(param_1 + 0x84) = 1;
        *(undefined4 *)(param_1 + 0x2c) = 0;
      }
    }
  }
  *(int *)(param_1 + 0x70) = iVar1 + 1;
  return;
}



/* ==== arena_realloc @ 0010395f ==== */

void * arena_realloc(void *param_1,ulong param_2)

{
  void *__dest;
  
  if (param_1 == (void *)0x0) {
    __dest = (void *)arena_malloc(param_2);
  }
  else if (param_2 == 0) {
    __dest = (void *)0x0;
  }
  else if (*(ulong *)((long)param_1 + -0x20) < param_2) {
    __dest = (void *)arena_malloc(param_2);
    if (__dest != (void *)0x0) {
      memcpy(__dest,param_1,*(size_t *)((long)param_1 + -0x20));
    }
  }
  else {
    *(ulong *)((long)param_1 + -0x20) = param_2;
    __dest = param_1;
  }
  return __dest;
}



/* ==== serve_client @ 001039be ==== */

void serve_client(undefined4 param_1)

{
  char cVar1;
  int iVar2;
  void *pvVar3;
  long lVar4;
  size_t sVar5;
  int *piVar6;
  ulong uVar7;
  char *pcVar8;
  ulong uVar9;
  long *plVar10;
  char *pcVar11;
  uint uVar12;
  ulong uVar13;
  uint uVar14;
  ulong uVar15;
  long in_FS_OFFSET;
  byte bVar16;
  int local_20c;
  uint local_208 [2];
  long *local_200;
  long local_1f8;
  void *local_1f0;
  undefined2 local_1e8;
  undefined1 local_1e6;
  undefined1 local_1e5;
  undefined4 local_1e4;
  undefined2 local_1e0;
  undefined1 local_1de;
  undefined1 local_1dd;
  undefined4 local_1dc;
  undefined2 local_1d8;
  undefined1 local_1d6;
  undefined1 local_1d5;
  undefined4 local_1d4;
  undefined2 local_1d0;
  undefined1 local_1ce;
  undefined1 local_1cd;
  undefined4 local_1cc;
  char local_1c8 [16];
  undefined2 local_1b8;
  undefined1 uStack_1b6;
  undefined1 uStack_1b5;
  undefined4 uStack_1b4;
  char local_1b0 [32];
  undefined2 local_190;
  undefined1 uStack_18e;
  undefined1 uStack_18d;
  undefined4 uStack_18c;
  int local_188;
  int local_184;
  int local_180;
  int local_17c;
  int local_178;
  undefined4 local_174;
  int local_170;
  int local_16c;
  undefined2 local_168;
  undefined1 local_166;
  undefined1 local_165;
  undefined4 local_164;
  undefined2 local_160;
  undefined1 local_15e;
  undefined1 local_15d;
  undefined4 local_15c;
  undefined2 local_158;
  undefined1 local_156;
  undefined1 local_155;
  undefined4 local_154;
  undefined8 local_148;
  undefined8 uStack_140;
  char local_138 [48];
  ulong local_108;
  undefined8 local_100;
  undefined8 uStack_f8;
  undefined8 local_40;
  
  bVar16 = 0;
  local_40 = *(undefined8 *)(in_FS_OFFSET + 0x28);
  pvVar3 = calloc(1,0x85e70);
  if (pvVar3 == (void *)0x0) {
                    /* WARNING: Subroutine does not return */
    _exit(0x6f);
  }
  *(undefined8 *)((long)pvVar3 + 0x200) = 0x80;
  *(code **)((long)pvVar3 + 0x208) = complete_reject;
  *(undefined8 *)((long)pvVar3 + 0x210) = stderr;
  *(void **)((long)pvVar3 + 0x218) = pvVar3;
  *(long *)((long)pvVar3 + 0x85e50) = (long)pvVar3 + 0x5e50;
  *(undefined8 *)((long)pvVar3 + 0x85e58) = 0x80000;
  lVar4 = getrandom(&local_108,0x18,0);
  if (lVar4 != 0x18) {
                    /* WARNING: Subroutine does not return */
    _exit(0x71);
  }
  local_148 = local_100;
  uStack_140 = uStack_f8;
  local_1f8 = 0x400000020;
  local_1f0 = (void *)0xc000003e00010015;
  local_1e8 = 6;
  local_1e6 = 0;
  local_1e5 = 0;
  local_1e4 = 0x80000000;
  local_1e0 = 0x20;
  local_1de = 0;
  local_1dd = 0;
  local_1dc = 0;
  local_1d8 = 0x15;
  local_1d6 = 0;
  local_1d5 = 1;
  local_1d4 = 0;
  local_1d0 = 6;
  local_1ce = 0;
  local_1cd = 0;
  local_1cc = 0x7fff0000;
  local_1c8[0] = '\x15';
  local_1c8[1] = '\0';
  local_1c8[2] = 0;
  local_1c8[3] = 1;
  local_1c8[4] = '\x01';
  local_1c8[5] = '\0';
  local_1c8[6] = '\0';
  local_1c8[7] = '\0';
  local_1c8[8] = '\x06';
  local_1c8[9] = '\0';
  local_1c8[10] = 0;
  local_1c8[0xb] = 0;
  local_1c8[0xc] = '\0';
  local_1c8[0xd] = '\0';
  local_1c8[0xe] = -1;
  local_1c8[0xf] = '\x7f';
  local_1b8 = 0x15;
  uStack_1b6 = 0;
  uStack_1b5 = 1;
  uStack_1b4 = 3;
  local_1b0[0] = '\x06';
  local_1b0[1] = '\0';
  local_1b0[2] = 0;
  local_1b0[3] = 0;
  local_1b0[4] = '\0';
  local_1b0[5] = '\0';
  local_1b0[6] = -1;
  local_1b0[7] = '\x7f';
  local_1b0[8] = '\x15';
  local_1b0[9] = '\0';
  local_1b0[10] = 0;
  local_1b0[0xb] = 1;
  local_1b0[0xc] = '\x02';
  local_1b0[0xd] = '\0';
  local_1b0[0xe] = '\0';
  local_1b0[0xf] = '\0';
  local_1b0[0x10] = '\x06';
  local_1b0[0x11] = '\0';
  local_1b0[0x12] = 0;
  local_1b0[0x13] = 0;
  local_1b0[0x14] = '\0';
  local_1b0[0x15] = '\0';
  local_1b0[0x16] = -1;
  local_1b0[0x17] = '\x7f';
  local_1b0[0x18] = '\x15';
  local_1b0[0x19] = '\0';
  local_1b0[0x1a] = 0;
  local_1b0[0x1b] = 1;
  local_1b0[0x1c] = '\x01';
  local_1b0[0x1d] = '\x01';
  local_1b0[0x1e] = '\0';
  local_1b0[0x1f] = '\0';
  local_190 = 6;
  uStack_18e = 0;
  uStack_18d = 0;
  uStack_18c = 0x7fff0000;
  local_188 = 0x1000015;
  local_184 = 0xf;
  local_180 = 6;
  local_17c = 0x7fff0000;
  local_178 = 0x1000015;
  local_174 = 0x3c;
  local_170 = 6;
  local_16c = 0x7fff0000;
  local_168 = 0x15;
  local_166 = 0;
  local_165 = 1;
  local_164 = 0xe7;
  local_160 = 6;
  local_15e = 0;
  local_15d = 0;
  local_15c = 0x7fff0000;
  local_158 = 6;
  local_156 = 0;
  local_155 = 0;
  local_154 = 0x50001;
  local_208[0] = CONCAT22(local_208[0]._2_2_,0x15);
  local_200 = &local_1f8;
  iVar2 = prctl(0x26,1,0,0,0);
  if (iVar2 == 0) {
    iVar2 = prctl(0x16,2,local_208);
    if (iVar2 == 0) {
      __snprintf_chk(&local_108,0xc0,1,0xc0,
                     "BZOG/3.7 node=bbz-order-02 registry=online certificate=required nonce=%016lx\n"
                     ,local_108 | 1);
      iVar2 = write_all(param_1,&local_108,0x57);
      if (iVar2 != 0) {
                    /* WARNING: Subroutine does not return */
        _exit(0);
      }
      local_20c = 0;
      do {
        local_208[0] = 0;
        iVar2 = read_all(param_1,local_208,4);
        if (iVar2 != 0) {
LAB_0010410a:
                    /* WARNING: Subroutine does not return */
          _exit(0);
        }
        uVar14 = local_208[0] >> 0x18 | (local_208[0] & 0xff0000) >> 8 |
                 (local_208[0] & 0xff00) << 8 | local_208[0] << 0x18;
        local_20c = local_20c + 1;
        __snprintf_chk(local_138,0x28,1,0x28,&DAT_0012124b,local_108 | 1,local_20c);
        if (0x3fff < uVar14 - 1) {
          send_status(param_1,local_138,&DAT_00121255,"Order envelope violates gateway limits");
          goto LAB_0010410a;
        }
        uVar7 = (ulong)uVar14;
        iVar2 = read_all(param_1,(long)pvVar3 + 0x620,uVar7);
        if (iVar2 != 0) goto LAB_0010410a;
        *(undefined1 *)((long)pvVar3 + (ulong)uVar14 + 0x620) = 0;
        plVar10 = &local_1f8;
        for (lVar4 = 0x24; lVar4 != 0; lVar4 = lVar4 + -1) {
          *(undefined4 *)plVar10 = 0;
          plVar10 = (long *)((long)plVar10 + (ulong)bVar16 * -8 + 4);
        }
        *(undefined8 *)((long)pvVar3 + 0x85e60) = 0;
        active_expat_arena = (long)pvVar3 + 0x85e50;
        local_1f0 = pvVar3;
        local_1f8 = XML_ParserCreate_MM(0,memory_0,0);
        if (local_1f8 == 0) {
LAB_001043e6:
          local_1f8 = 0;
          active_expat_arena = 0;
          send_status(param_1,local_138,&DAT_00121273,"Malformed order envelope");
          goto LAB_0010410a;
        }
        XML_SetUserData(local_1f8,&local_1f8);
        XML_SetElementHandler(local_1f8,start_element,end_element);
        XML_SetCharacterDataHandler(local_1f8,character_data);
        XML_SetStartDoctypeDeclHandler(local_1f8,start_doctype);
        XML_SetExternalEntityRefHandler(local_1f8,external_entity);
        XML_SetProcessingInstructionHandler(local_1f8,processing_instruction);
        XML_SetParamEntityParsing(local_1f8,0);
        cVar1 = XML_SetHashSalt16Bytes(local_1f8,&local_148);
        if (cVar1 == '\0') {
          XML_ParserFree(local_1f8);
          goto LAB_001043e6;
        }
        uVar13 = 0;
        do {
          uVar9 = uVar7 - uVar13;
          if (0x80 < uVar9) {
            uVar9 = 0x80;
          }
          uVar15 = uVar13 + uVar9;
          iVar2 = XML_Parse(local_1f8,uVar13 + (long)pvVar3 + 0x620,uVar9,uVar7 == uVar15);
          if (iVar2 != 1) {
            XML_ParserFree(local_1f8);
            goto LAB_001043e6;
          }
          uVar13 = uVar15;
        } while (uVar15 < uVar7);
        XML_ParserFree(local_1f8);
        local_1f8 = 0;
        active_expat_arena = 0;
        if (((((local_184 == 0) || (local_16c != 0 || local_188 != 0)) || (local_180 == 0)) ||
            ((local_17c == 0 || (local_178 == 0)))) ||
           ((local_170 != 3 ||
            ((CONCAT44(uStack_1b4,CONCAT13(uStack_1b5,CONCAT12(uStack_1b6,local_1b8))) == 0 ||
             (CONCAT44(uStack_18c,CONCAT13(uStack_18d,CONCAT12(uStack_18e,local_190))) == 0))))))
        goto LAB_001043e6;
        iVar2 = strcmp(local_1b0,"IOS-0DAY-RCE");
        if (iVar2 == 0) {
          iVar2 = strcmp(local_1c8,"preview");
          if (iVar2 == 0) {
            uVar7 = *(ulong *)((long)pvVar3 + 0x200);
            if (uVar7 < 0x621) {
              lVar4 = ((uVar7 + 2) / 3) * 4;
              pcVar8 = (char *)((long)pvVar3 + 0x4621);
              uVar13 = 0;
              while (uVar13 < uVar7) {
                uVar9 = uVar13 + 1;
                if (uVar9 < uVar7) {
                  uVar9 = uVar13 + 2;
                  uVar14 = (uint)*(byte *)((long)pvVar3 + uVar13 + 1);
                  if (uVar9 < uVar7) {
                    uVar12 = (uint)*(byte *)((long)pvVar3 + uVar13 + 2);
                    uVar9 = uVar13 + 3;
                  }
                  else {
                    uVar12 = 0;
                  }
                }
                else {
                  uVar14 = 0;
                  uVar12 = 0;
                }
                uVar14 = uVar14 << 8 | (uint)*(byte *)((long)pvVar3 + uVar13) << 0x10 | uVar12;
                *pcVar8 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
                          [*(byte *)((long)pvVar3 + uVar13) >> 2];
                pcVar8[1] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
                            [uVar14 >> 0xc & 0x3f];
                pcVar8[2] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
                            [uVar14 >> 6 & 0x3f];
                pcVar8[3] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
                            [uVar12 & 0x3f];
                pcVar8 = pcVar8 + 4;
                uVar13 = uVar9;
              }
              if ((uVar7 % 3 != 0) &&
                 (*(undefined1 *)((long)pvVar3 + lVar4 + 0x4620) = 0x3d, uVar7 % 3 == 1)) {
                *(undefined1 *)((long)pvVar3 + lVar4 + 0x461f) = 0x3d;
              }
              *(undefined1 *)((long)pvVar3 + lVar4 + 0x4621) = 0;
              sVar5 = strlen(local_138);
              lVar4 = lVar4 + 0x58 + sVar5;
              iVar2 = __snprintf_chk((long)pvVar3 + 0x4e4e,0x1000,1,0x1000,"%s%s%s%s%s",
                                     "<response request=\"",local_138,
                                     "\"><status>OK</status><preview encoding=\"base64\">",
                                     (char *)((long)pvVar3 + 0x4621),"</preview></response>");
              if ((iVar2 < 0) || (lVar4 != iVar2)) goto LAB_0010410a;
              iVar2 = send_frame(param_1,(long)pvVar3 + 0x4e4e,lVar4);
            }
            else {
              iVar2 = send_status(param_1,local_138,&DAT_00121292,
                                  "Preview window exceeds gateway policy");
            }
            if (iVar2 != 0) goto LAB_0010410a;
          }
          else {
            iVar2 = strcmp(local_1c8,"purchase");
            if (iVar2 == 0) {
              sVar5 = strlen(local_138);
              pcVar8 = local_138;
              pcVar11 = (char *)((long)pvVar3 + 0x220);
              for (uVar7 = (ulong)((int)sVar5 + 1); uVar7 != 0; uVar7 = uVar7 - 1) {
                *pcVar11 = *pcVar8;
                pcVar8 = pcVar8 + (ulong)bVar16 * -2 + 1;
                pcVar11 = pcVar11 + (ulong)bVar16 * -2 + 1;
              }
              (**(code **)((long)pvVar3 + 0x208))(pvVar3,param_1);
            }
            else {
              send_status(param_1,local_138,&DAT_00121292,"Unsupported order transaction mode");
            }
          }
        }
        else {
          send_status(param_1,local_138,&DAT_00121285,"Requested inventory unit is unavailable");
        }
        if (local_20c == 2) goto LAB_0010410a;
      } while( true );
    }
    piVar6 = __errno_location();
    iVar2 = *piVar6;
    perror("worker confinement filter");
    *piVar6 = iVar2;
  }
  else {
    perror("worker confinement initialization");
  }
                    /* WARNING: Subroutine does not return */
  _exit(0x70);
}



/* ==== character_data @ 00104408 ==== */

void character_data(long param_1,byte *param_2,int param_3)

{
  byte bVar1;
  char cVar2;
  char cVar3;
  ulong uVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  size_t sVar8;
  long lVar9;
  byte *pbVar10;
  ulong uVar11;
  ulong uVar12;
  long in_FS_OFFSET;
  uint local_cc;
  undefined1 local_c8 [136];
  long local_40;
  
  local_40 = *(long *)(in_FS_OFFSET + 0x28);
  if (*(int *)(param_1 + 0x8c) != 0) goto LAB_0010465e;
  if (*(int *)(param_1 + 0x84) != 0) {
    if ((*(int *)(param_1 + 0x28) != 0) && (*(long *)(param_1 + 0x20) == 0)) {
      *(undefined4 *)(param_1 + 0x28) = 0;
    }
    if (param_3 < 1) {
      uVar12 = 0;
    }
    else {
      pbVar10 = param_2 + param_3;
      uVar11 = 0;
      do {
        bVar1 = *param_2;
        uVar12 = uVar11;
        if ((0x20 < bVar1) || ((0x100002600U >> ((ulong)bVar1 & 0x3f) & 1) == 0)) {
          if ((*(int *)(param_1 + 0x28) != 0) || (uVar4 = *(ulong *)(param_1 + 0x20), 3 < uVar4)) {
LAB_00104636:
            stop_invalid(param_1);
            goto LAB_0010465e;
          }
          *(ulong *)(param_1 + 0x20) = uVar4 + 1;
          *(byte *)(param_1 + 0x18 + uVar4) = bVar1;
          if (*(long *)(param_1 + 0x20) == 4) {
            uVar5 = base64_value(*(undefined1 *)(param_1 + 0x18));
            uVar6 = base64_value(*(undefined1 *)(param_1 + 0x19));
            cVar2 = *(char *)(param_1 + 0x1a);
            local_cc = 0;
            if (cVar2 != '=') {
              local_cc = base64_value(cVar2);
            }
            cVar3 = *(char *)(param_1 + 0x1b);
            uVar7 = 0;
            if (cVar3 != '=') {
              uVar7 = base64_value(cVar3);
            }
            if (((int)(uVar5 | uVar6 | local_cc | uVar7) < 0) ||
               (((cVar3 != '=' && (cVar2 == '=')) ||
                (uVar7 = uVar5 << 0x12 | uVar6 << 0xc | local_cc << 6 | uVar7, 0x7f < uVar11))))
            goto LAB_00104636;
            uVar12 = uVar11 + 1;
            local_c8[uVar11] = (char)(uVar7 >> 0x10);
            if (cVar2 != '=') {
              if (0x7f < uVar12) goto LAB_00104636;
              local_c8[uVar11 + 1] = (char)(uVar7 >> 8);
              uVar12 = uVar11 + 2;
            }
            if (cVar3 == '=') {
              *(undefined4 *)(param_1 + 0x28) = 1;
            }
            else {
              if (0x7f < uVar12) goto LAB_00104636;
              local_c8[uVar12] = (char)uVar7;
              uVar12 = uVar12 + 1;
            }
            *(undefined8 *)(param_1 + 0x20) = 0;
          }
        }
        param_2 = param_2 + 1;
        uVar11 = uVar12;
      } while (param_2 != pbVar10);
    }
    if (*(long *)(param_1 + 0x10) + uVar12 < 0x621) {
      memcpy((void *)(*(long *)(param_1 + 0x10) + *(long *)(param_1 + 8)),local_c8,uVar12);
      *(long *)(param_1 + 0x10) = *(long *)(param_1 + 0x10) + uVar12;
    }
    else {
      stop_invalid(param_1);
    }
    goto LAB_0010465e;
  }
  if (*(int *)(param_1 + 0x2c) == 1) {
    if (-1 < param_3) {
      sVar8 = (size_t)param_3;
      if (*(long *)(param_1 + 0x40) + sVar8 < 0x10) {
        memcpy((void *)(param_1 + 0x30 + *(long *)(param_1 + 0x40)),param_2,sVar8);
        lVar9 = sVar8 + *(long *)(param_1 + 0x40);
        *(long *)(param_1 + 0x40) = lVar9;
        *(undefined1 *)(param_1 + 0x30 + lVar9) = 0;
        if (*(int *)(param_1 + 0x2c) == 2) goto LAB_001046ee;
        goto LAB_0010445e;
      }
    }
    stop_invalid(param_1);
    goto LAB_0010465e;
  }
  if (*(int *)(param_1 + 0x2c) == 2) {
    if (-1 < param_3) {
LAB_001046ee:
      sVar8 = (size_t)param_3;
      if (*(long *)(param_1 + 0x68) + sVar8 < 0x20) {
        memcpy((void *)(*(long *)(param_1 + 0x68) + param_1 + 0x48),param_2,sVar8);
        lVar9 = sVar8 + *(long *)(param_1 + 0x68);
        *(long *)(param_1 + 0x68) = lVar9;
        *(undefined1 *)(param_1 + 0x48 + lVar9) = 0;
        goto LAB_0010445e;
      }
    }
    stop_invalid(param_1);
  }
  else {
LAB_0010445e:
    if ((*(int *)(param_1 + 0x2c) == 0) && (0 < param_3)) {
      pbVar10 = param_2 + param_3;
      do {
        if ((0x20 < *param_2) || ((0x100002600U >> ((ulong)*param_2 & 0x3f) & 1) == 0)) {
          stop_invalid(param_1);
          break;
        }
        param_2 = param_2 + 1;
      } while (param_2 != pbVar10);
    }
  }
LAB_0010465e:
  if (local_40 != *(long *)(in_FS_OFFSET + 0x28)) {
                    /* WARNING: Subroutine does not return */
    __stack_chk_fail();
  }
  return;
}



/* ==== main @ 00104790 ==== */

uint main(uint param_1,undefined8 *param_2)

{
  int iVar1;
  int iVar2;
  __pid_t _Var3;
  ssize_t sVar4;
  int *piVar5;
  long in_FS_OFFSET;
  undefined8 local_68;
  undefined8 local_60;
  sockaddr local_58;
  undefined8 local_48;
  undefined8 local_40;
  long local_30;
  
  local_30 = *(long *)(in_FS_OFFSET + 0x28);
  if (param_1 == 2) {
    iVar1 = strcmp((char *)param_2[1],"--healthcheck");
    if (iVar1 == 0) {
      iVar1 = parse_port();
      if ((-1 < iVar1) && (iVar2 = socket(2,0x80001,0), -1 < iVar2)) {
        local_68 = 2;
        local_60 = 0;
        setsockopt(iVar2,1,0x14,&local_68,0x10);
        local_58.sa_data[2] = '\0';
        local_58.sa_data[3] = '\0';
        local_58.sa_data[4] = '\0';
        local_58.sa_data[5] = '\0';
        local_58.sa_data[6] = '\0';
        local_58.sa_data[7] = '\0';
        local_58.sa_data[8] = '\0';
        local_58.sa_data[9] = '\0';
        local_58.sa_data[10] = '\0';
        local_58.sa_data[0xb] = '\0';
        local_58.sa_data[0xc] = '\0';
        local_58.sa_data[0xd] = '\0';
        local_58.sa_family = 2;
        local_58.sa_data._0_2_ = (ushort)iVar1 << 8 | (ushort)iVar1 >> 8;
        iVar1 = inet_pton(2,"127.0.0.1",local_58.sa_data + 2);
        if ((iVar1 == 1) && (iVar1 = connect(iVar2,&local_58,0x10), iVar1 == 0)) {
          local_48 = 0;
          local_40 = 0;
          sVar4 = read(iVar2,&local_48,0xf);
          close(iVar2);
          param_1 = 1;
          if (7 < sVar4) {
            iVar1 = memcmp(&local_48,&DAT_001212ed,8);
            param_1 = (uint)(iVar1 != 0);
          }
        }
        else {
          close(iVar2);
          param_1 = 1;
        }
      }
      goto LAB_001048cd;
    }
  }
  else if (param_1 == 1) {
    iVar1 = parse_port();
    if (iVar1 < 0) {
      fwrite("order gateway configuration rejected\n",1,0x25,stderr);
      param_1 = 2;
    }
    else {
      signal(0xd,(__sighandler_t)0x1);
      signal(0x11,(__sighandler_t)0x1);
      iVar2 = socket(2,0x80001,0);
      if (iVar2 < 0) {
        perror("socket");
      }
      else {
        local_68 = CONCAT44(local_68._4_4_,1);
        setsockopt(iVar2,1,2,&local_68,4);
        local_58.sa_data[2] = '\0';
        local_58.sa_data[3] = '\0';
        local_58.sa_data[4] = '\0';
        local_58.sa_data[5] = '\0';
        local_58.sa_data[6] = '\0';
        local_58.sa_data[7] = '\0';
        local_58.sa_data[8] = '\0';
        local_58.sa_data[9] = '\0';
        local_58.sa_data[10] = '\0';
        local_58.sa_data[0xb] = '\0';
        local_58.sa_data[0xc] = '\0';
        local_58.sa_data[0xd] = '\0';
        local_58.sa_family = 2;
        local_58.sa_data._0_2_ = (ushort)iVar1 << 8 | (ushort)iVar1 >> 8;
        iVar1 = bind(iVar2,&local_58,0x10);
        if ((iVar1 == 0) && (iVar1 = listen(iVar2,0x40), iVar1 == 0)) {
          do {
            while (iVar1 = accept(iVar2,(sockaddr *)0x0,(socklen_t *)0x0), -1 < iVar1) {
              _Var3 = fork();
              if (_Var3 < 0) {
                close(iVar1);
              }
              else {
                if (_Var3 == 0) {
                  close(iVar2);
                  serve_client(iVar1);
                  goto LAB_00104a9f;
                }
                close(iVar1);
              }
            }
            piVar5 = __errno_location();
          } while (*piVar5 == 4);
          perror("accept");
          close(iVar2);
        }
        else {
          perror("listen");
          close(iVar2);
        }
      }
    }
    goto LAB_001048cd;
  }
  __fprintf_chk(stderr,1,"usage: %s [--healthcheck]\n",*param_2);
  param_1 = 2;
LAB_001048cd:
  if (local_30 == *(long *)(in_FS_OFFSET + 0x28)) {
    return param_1;
  }
LAB_00104a9f:
                    /* WARNING: Subroutine does not return */
  __stack_chk_fail();
}



