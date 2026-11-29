/* ==== sub_0x1184 @ 0x1184 ==== */

undefined8 sub_0x1184(ulong param_1)

{
  byte *pbVar1;
  int iVar2;
  undefined8 *puVar3;
  uint *puVar4;
  undefined8 uVar5;
  long lVar6;
  byte bVar7;
  int *piVar8;
  int *in_R8;
  long lVar9;
  long *in_R9;
  ulong uVar10;
  bool bVar11;
  
  if (((in_R8 == (int *)0x0) || (in_R9 == (long *)0x0)) || (*in_R9 != 0xa4)) {
    return 0;
  }
  if (DAT_00003270 < in_R8) {
    return 0;
  }
  if (DAT_00003270 < IMAGE_DOS_HEADER_00000000.e_program + 100) {
    return 0;
  }
  if ((int *)((long)DAT_00003270 + -0xa3) < in_R8) {
    return 0;
  }
  puVar3 = (undefined8 *)(DAT_00003268 + 8);
  for (lVar6 = 0; lVar6 != DAT_00003260; lVar6 = lVar6 + 1) {
    piVar8 = (int *)*puVar3;
    if (in_R8 < piVar8) {
LAB_0000121d:
      if (piVar8 < in_R8 + 0x29) {
        return 0;
      }
    }
    else {
      if (in_R8 < (int *)(puVar3[1] + (long)piVar8)) {
        return 0;
      }
      if (in_R8 == piVar8) goto LAB_0000121d;
    }
    puVar3 = puVar3 + 4;
  }
  if (DAT_00003258 != '\0') {
    uVar10 = 0;
    param_1 = CONCAT71((int7)(param_1 >> 8),1);
    lVar6 = DAT_00003250;
    for (lVar9 = 0; lVar9 != DAT_00003240; lVar9 = lVar9 + 1) {
      if ((*(int **)(lVar6 + 8) <= in_R8) &&
         (in_R8 + 0x29 <= *(int **)(lVar6 + 8) + *(long *)(lVar6 + 0x18) * 0x400)) {
        uVar10 = param_1 & 0xffffffff;
      }
      lVar6 = lVar6 + DAT_00003248;
    }
    if ((char)uVar10 == '\0') {
      return 0;
    }
    puVar3 = DAT_00003238;
    for (lVar6 = 0; lVar6 != DAT_00003230; lVar6 = lVar6 + 1) {
      piVar8 = (int *)*puVar3;
      if (in_R8 < piVar8) {
LAB_000012c8:
        if (piVar8 < in_R8 + 0x29) {
          return 0;
        }
      }
      else {
        if (in_R8 < (int *)(puVar3[1] + (long)piVar8)) {
          return 0;
        }
        if (in_R8 == piVar8) goto LAB_000012c8;
      }
      puVar3 = puVar3 + 7;
    }
    if (DAT_00003228 != 0) {
      puVar4 = (uint *)(DAT_00003228 + 0x10);
      for (uVar10 = 0; uVar10 < *(uint *)(DAT_00003228 + 4); uVar10 = uVar10 + 1) {
        param_1 = (ulong)*puVar4;
        if ((*puVar4 - 5 < 2) && ((*(byte *)((long)puVar4 + 0x22) & 2) != 0)) {
          piVar8 = *(int **)(puVar4 + 2);
          if (piVar8 <= in_R8) {
            if (in_R8 < piVar8 + *(long *)(puVar4 + 6) * 0x400) {
              return 0;
            }
            if (in_R8 != piVar8) goto LAB_00001338;
          }
          if (piVar8 < in_R8 + 0x29) {
            return 0;
          }
        }
LAB_00001338:
        puVar4 = (uint *)((long)puVar4 + (ulong)*(uint *)(DAT_00003228 + 8));
      }
    }
  }
  piVar8 = in_R8 + 9;
  in_R8[2] = 2;
  in_R8[3] = -0x80000000;
  in_R8[4] = 0;
  FUN_00001163(param_1,piVar8,0x80,(undefined8 *)piVar8);
  uVar5 = 0x8000000000000019;
  if (*in_R8 != 1) goto LAB_000014af;
  iVar2 = in_R8[1];
  if (iVar2 == 2) {
    if (DAT_000032a2 == '\0') {
LAB_000013d1:
      uVar5 = 0x8000000000000006;
      goto LAB_000014af;
    }
    if (DAT_000032a1 == '\0') {
      FUN_00001171(param_1,piVar8,(undefined8 *)&DAT_00003290,(undefined8 *)(in_R8 + 5),0x10);
      DAT_000032a1 = '\x01';
      goto LAB_00001415;
    }
  }
  else {
    if (iVar2 != 3) {
      if (iVar2 == 1) {
        bVar11 = DAT_000032a0 != '\0';
        in_R8[4] = 1;
        *(char *)(in_R8 + 9) = bVar11 << 2 | (DAT_000032a1 != '\0') * '\x02' | DAT_000032a2 != '\0';
LAB_00001415:
        in_R8[2] = 0;
        in_R8[3] = 0;
        return 0;
      }
      uVar5 = 0x8000000000000003;
      goto LAB_000014af;
    }
    if ((DAT_000032a2 == '\0') || (DAT_000032a1 == '\0')) goto LAB_000013d1;
    if (DAT_000032a0 == '\0') {
      lVar6 = 0;
      bVar7 = 0;
      do {
        lVar9 = lVar6 + 0x14;
        pbVar1 = &DAT_00003290 + lVar6;
        lVar6 = lVar6 + 1;
        bVar7 = bVar7 | *(byte *)((long)in_R8 + lVar9) ^ *pbVar1;
      } while (lVar6 != 0x10);
      if (bVar7 == 0) {
        FUN_00001171(param_1,piVar8,DAT_00003278,(undefined8 *)piVar8,DAT_00003280);
        puVar3 = DAT_00003278;
        DAT_000032a0 = 1;
        in_R8[4] = (int)DAT_00003280;
        in_R8[2] = 0;
        in_R8[3] = 0;
        FUN_00001163(param_1,piVar8,0x80,puVar3);
        DAT_00003280 = 0;
        return 0;
      }
    }
  }
  uVar5 = 0x800000000000000f;
LAB_000014af:
  *(undefined8 *)(in_R8 + 2) = uVar5;
  return 0;
}



