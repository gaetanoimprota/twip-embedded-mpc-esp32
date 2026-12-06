/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * qpkwik.c
 *
 * Code generation for function 'qpkwik'
 *
 */

/* Include files */
#include "qpkwik.h"
#include "minOrMax.h"
#include "norm.h"
#include "rt_nonfinite.h"
#include "xgemv.h"
#include "xgerc.h"
#include "xnrm2.h"
#include "rt_nonfinite.h"
#include <math.h>
#include <string.h>

/* Function Declarations */
static void DropConstraint(int kDrop, boolean_T iA[132], int *nA, int iC[132]);

static float KWIKfactor(const float Ac[924], const int iC[132], int nA,
                        const float Linv[49], float RLinv[49], float D[49],
                        float H[49]);

static float rt_roundf_snf(float u);

/* Function Definitions */
static void DropConstraint(int kDrop, boolean_T iA[132], int *nA, int iC[132])
{
  int i;
  int q0;
  if (kDrop > 0) {
    iA[iC[kDrop - 1] - 1] = false;
    if (kDrop < *nA) {
      q0 = *nA;
      if (q0 < -2147483647) {
        q0 = MIN_int32_T;
      } else {
        q0--;
      }
      for (i = kDrop; i <= q0; i++) {
        iC[i - 1] = iC[i];
      }
    }
    iC[*nA - 1] = 0;
    q0 = *nA;
    if (q0 < -2147483647) {
      *nA = MIN_int32_T;
    } else {
      *nA = q0 - 1;
    }
  }
}

static float KWIKfactor(const float Ac[924], const int iC[132], int nA,
                        const float Linv[49], float RLinv[49], float D[49],
                        float H[49])
{
  float Q[49];
  float R[49];
  float TL[49];
  float tau[7];
  float work[7];
  float Status;
  float a;
  float atmp;
  float beta1;
  float f;
  int coltop;
  int exitg1;
  int i;
  int ia;
  int ii;
  int itau;
  int k;
  int knt;
  int lastv;
  unsigned int u;
  boolean_T exitg2;
  Status = 1.0F;
  memset(&RLinv[0], 0, 49U * sizeof(float));
  u = (unsigned int)nA;
  if ((unsigned int)nA > 2147483647U) {
    u = 2147483647U;
  }
  lastv = (int)u;
  for (i = 0; i < lastv; i++) {
    for (coltop = 0; coltop < 7; coltop++) {
      f = 0.0F;
      for (knt = 0; knt < 7; knt++) {
        f += Linv[coltop + 7 * knt] * Ac[(iC[i] + 132 * knt) - 1];
      }
      RLinv[coltop + 7 * i] = f;
    }
  }
  memcpy(&TL[0], &RLinv[0], 49U * sizeof(float));
  for (i = 0; i < 7; i++) {
    tau[i] = 0.0F;
    work[i] = 0.0F;
  }
  for (i = 0; i < 7; i++) {
    ii = i * 7 + i;
    if (i + 1 < 7) {
      atmp = TL[ii];
      coltop = ii + 2;
      tau[i] = 0.0F;
      beta1 = xnrm2(6 - i, TL, ii + 2);
      if (beta1 != 0.0F) {
        f = TL[ii];
        a = (float)fabs(f);
        beta1 = (float)fabs(beta1);
        if (a < beta1) {
          a /= beta1;
          beta1 *= (float)sqrt(a * a + 1.0F);
        } else if (a > beta1) {
          beta1 /= a;
          beta1 = a * (float)sqrt(beta1 * beta1 + 1.0F);
        } else if (rtIsNaNF(beta1)) {
          beta1 = rtNaNF;
        } else {
          beta1 = a * 1.41421354F;
        }
        if (f >= 0.0F) {
          beta1 = -beta1;
        }
        if ((float)fabs(beta1) < 9.86076132E-32F) {
          knt = 0;
          lastv = (ii - i) + 7;
          do {
            knt++;
            for (k = coltop; k <= lastv; k++) {
              TL[k - 1] *= 1.01412048E+31F;
            }
            beta1 *= 1.01412048E+31F;
            atmp *= 1.01412048E+31F;
          } while (((float)fabs(beta1) < 9.86076132E-32F) && (knt < 20));
          a = (float)fabs(atmp);
          beta1 = (float)fabs(xnrm2(6 - i, TL, ii + 2));
          if (a < beta1) {
            a /= beta1;
            beta1 *= (float)sqrt(a * a + 1.0F);
          } else if (a > beta1) {
            beta1 /= a;
            beta1 = a * (float)sqrt(beta1 * beta1 + 1.0F);
          } else if (rtIsNaNF(beta1)) {
            beta1 = rtNaNF;
          } else {
            beta1 = a * 1.41421354F;
          }
          if (atmp >= 0.0F) {
            beta1 = -beta1;
          }
          tau[i] = (beta1 - atmp) / beta1;
          a = 1.0F / (atmp - beta1);
          for (k = coltop; k <= lastv; k++) {
            TL[k - 1] *= a;
          }
          for (k = 0; k < knt; k++) {
            beta1 *= 9.86076132E-32F;
          }
          atmp = beta1;
        } else {
          tau[i] = (beta1 - f) / beta1;
          a = 1.0F / (f - beta1);
          lastv = (ii - i) + 7;
          for (k = coltop; k <= lastv; k++) {
            TL[k - 1] *= a;
          }
          atmp = beta1;
        }
      }
      TL[ii] = 1.0F;
      if (tau[i] != 0.0F) {
        lastv = 7 - i;
        knt = (ii - i) + 6;
        while ((lastv > 0) && (TL[knt] == 0.0F)) {
          lastv--;
          knt--;
        }
        knt = 6 - i;
        exitg2 = false;
        while ((!exitg2) && (knt > 0)) {
          coltop = (ii + (knt - 1) * 7) + 7;
          ia = coltop;
          do {
            exitg1 = 0;
            if (ia + 1 <= coltop + lastv) {
              if (TL[ia] != 0.0F) {
                exitg1 = 1;
              } else {
                ia++;
              }
            } else {
              knt--;
              exitg1 = 2;
            }
          } while (exitg1 == 0);
          if (exitg1 == 1) {
            exitg2 = true;
          }
        }
      } else {
        lastv = 0;
        knt = 0;
      }
      if (lastv > 0) {
        xgemv(lastv, knt, TL, ii + 8, TL, ii + 1, work);
        xgerc(lastv, knt, -tau[i], ii + 1, work, TL, ii + 8);
      }
      TL[ii] = atmp;
    } else {
      tau[6] = 0.0F;
    }
  }
  itau = 6;
  for (ia = 0; ia < 7; ia++) {
    for (i = 0; i <= ia; i++) {
      knt = i + 7 * ia;
      R[knt] = TL[knt];
    }
    lastv = ia + 2;
    if (lastv <= 7) {
      memset(&R[(ia * 7 + lastv) + -1], 0,
             (unsigned int)(-lastv + 8) * sizeof(float));
    }
    work[ia] = 0.0F;
  }
  for (i = 6; i >= 0; i--) {
    ii = (i + i * 7) + 8;
    if (i + 1 < 7) {
      TL[ii - 8] = 1.0F;
      if (tau[itau] != 0.0F) {
        lastv = 7 - i;
        knt = ii - i;
        while ((lastv > 0) && (TL[knt - 2] == 0.0F)) {
          lastv--;
          knt--;
        }
        knt = 6 - i;
        exitg2 = false;
        while ((!exitg2) && (knt > 0)) {
          coltop = ii + (knt - 1) * 7;
          ia = coltop;
          do {
            exitg1 = 0;
            if (ia <= (coltop + lastv) - 1) {
              if (TL[ia - 1] != 0.0F) {
                exitg1 = 1;
              } else {
                ia++;
              }
            } else {
              knt--;
              exitg1 = 2;
            }
          } while (exitg1 == 0);
          if (exitg1 == 1) {
            exitg2 = true;
          }
        }
      } else {
        lastv = 0;
        knt = 0;
      }
      if (lastv > 0) {
        xgemv(lastv, knt, TL, ii, TL, ii - 7, work);
        xgerc(lastv, knt, -tau[itau], ii - 7, work, TL, ii);
      }
      coltop = ii - 6;
      lastv = ii - i;
      for (k = coltop; k < lastv; k++) {
        TL[k - 1] *= -tau[itau];
      }
    }
    TL[ii - 8] = 1.0F - tau[itau];
    for (ia = 0; ia < i; ia++) {
      TL[(ii - ia) - 9] = 0.0F;
    }
    itau = i - 1;
  }
  memcpy(&Q[0], &TL[0], 49U * sizeof(float));
  u = (unsigned int)nA;
  if ((unsigned int)nA > 2147483647U) {
    u = 2147483647U;
  }
  i = 0;
  do {
    exitg1 = 0;
    if (i <= (int)u - 1) {
      if ((float)fabs(R[i + 7 * i]) < 1.0E-12F) {
        Status = -2.0F;
        exitg1 = 1;
      } else {
        i++;
      }
    } else {
      for (i = 0; i < 7; i++) {
        for (ia = 0; ia < 7; ia++) {
          beta1 = 0.0F;
          for (lastv = 0; lastv < 7; lastv++) {
            beta1 += Linv[lastv + 7 * i] * Q[lastv + 7 * ia];
          }
          TL[i + 7 * ia] = beta1;
        }
      }
      memset(&RLinv[0], 0, 49U * sizeof(float));
      for (ia = nA; ia >= 1; ia--) {
        lastv = 7 * (ia - 1);
        coltop = (ia + lastv) - 1;
        RLinv[coltop] = 1.0F;
        for (k = ia; k <= nA; k++) {
          knt = (ia + 7 * (k - 1)) - 1;
          RLinv[knt] /= R[coltop];
        }
        if (ia > 1) {
          for (i = 0; i <= ia - 2; i++) {
            for (k = ia; k <= nA; k++) {
              coltop = 7 * (k - 1);
              knt = i + coltop;
              RLinv[knt] -= R[i + lastv] * RLinv[(ia + coltop) - 1];
            }
          }
        }
      }
      if (nA > 2147483646) {
        knt = MAX_int32_T;
      } else {
        knt = nA + 1;
      }
      for (i = 0; i < 7; i++) {
        for (ia = i + 1; ia < 8; ia++) {
          lastv = i + 7 * (ia - 1);
          H[lastv] = 0.0F;
          for (k = knt; k < 8; k++) {
            coltop = 7 * (k - 1);
            H[lastv] -= TL[i + coltop] * TL[(ia + coltop) - 1];
          }
          H[(ia + 7 * i) - 1] = H[lastv];
        }
      }
      u = (unsigned int)nA;
      if ((unsigned int)nA > 2147483647U) {
        u = 2147483647U;
      }
      lastv = (int)u;
      for (ia = 0; ia < lastv; ia++) {
        for (i = 0; i < 7; i++) {
          coltop = i + 7 * ia;
          D[coltop] = 0.0F;
          for (k = ia + 1; k <= nA; k++) {
            knt = 7 * (k - 1);
            D[coltop] += TL[i + knt] * RLinv[ia + knt];
          }
        }
      }
      exitg1 = 1;
    }
  } while (exitg1 == 0);
  return Status;
}

static float rt_roundf_snf(float u)
{
  float y;
  if ((float)fabs(u) < 8.388608E+6F) {
    if (u >= 0.5F) {
      y = (float)floor(u + 0.5F);
    } else if (u > -0.5F) {
      y = u * 0.0F;
    } else {
      y = (float)ceil(u - 0.5F);
    }
  } else {
    y = u;
  }
  return y;
}

int qpkwik(const float Linv[49], const float Hinv[49], const float f[7],
           const float Ac[924], const float b[132], boolean_T iA[132],
           float x[7], float lambda[132])
{
  float cTol[132];
  float D[49];
  float H[49];
  float RLinv[49];
  float U[49];
  float Opt[14];
  float Rhs[14];
  float r[7];
  float z[7];
  float Xnorm0;
  float b_Ac;
  float cMin;
  float cVal;
  float rMin;
  float t1;
  int iC[132];
  int b_i;
  int exitg1;
  int exitg3;
  int i;
  int iSave;
  int k;
  int kDrop;
  int kNext;
  int nA;
  int status;
  int tmp;
  unsigned int u;
  boolean_T ColdReset;
  boolean_T DualFeasible;
  boolean_T cTolComputed;
  boolean_T exitg2;
  boolean_T exitg4;
  boolean_T guard1;
  boolean_T guard2;
  for (i = 0; i < 7; i++) {
    x[i] = 0.0F;
  }
  memset(&lambda[0], 0, 132U * sizeof(float));
  status = 1;
  for (i = 0; i < 7; i++) {
    r[i] = 0.0F;
  }
  rMin = 0.0F;
  cTolComputed = false;
  for (i = 0; i < 132; i++) {
    cTol[i] = 1.0F;
    iC[i] = 0;
  }
  nA = 0;
  for (i = 0; i < 132; i++) {
    if (iA[i]) {
      nA++;
      iC[nA - 1] = i + 1;
    }
  }
  guard1 = false;
  if (nA > 0) {
    for (i = 0; i < 14; i++) {
      Opt[i] = 0.0F;
    }
    for (i = 0; i < 7; i++) {
      Rhs[i] = f[i];
      Rhs[i + 7] = 0.0F;
    }
    DualFeasible = false;
    tmp = (int)rt_roundf_snf(0.3F * (float)nA);
    ColdReset = false;
    do {
      exitg3 = 0;
      if ((!DualFeasible) && (nA > 0) && (status <= 40)) {
        cVal = KWIKfactor(Ac, iC, nA, Linv, RLinv, D, H);
        if (cVal < 0.0F) {
          if (ColdReset) {
            status = -2;
            exitg3 = 2;
          } else {
            nA = 0;
            memset(&iA[0], 0, 132U * sizeof(boolean_T));
            memset(&iC[0], 0, 132U * sizeof(int));
            ColdReset = true;
          }
        } else {
          b_i = (unsigned char)nA;
          for (kNext = 0; kNext < b_i; kNext++) {
            Rhs[kNext + 7] = b[iC[kNext] - 1];
            for (i = kNext + 1; i <= nA; i++) {
              iSave = (i + 7 * kNext) - 1;
              U[iSave] = 0.0F;
              for (k = 0; k < b_i; k++) {
                U[iSave] += RLinv[(i + 7 * k) - 1] * RLinv[kNext + 7 * k];
              }
              U[kNext + 7 * (i - 1)] = U[iSave];
            }
          }
          for (i = 0; i < 7; i++) {
            cVal = 0.0F;
            for (iSave = 0; iSave < 7; iSave++) {
              cVal += H[i + 7 * iSave] * Rhs[iSave];
            }
            Opt[i] = cVal;
            for (k = 0; k < b_i; k++) {
              Opt[i] += D[i + 7 * k] * Rhs[k + 7];
            }
          }
          cMin = -1.0E-12F;
          kDrop = 0;
          for (i = 0; i < b_i; i++) {
            cVal = 0.0F;
            for (iSave = 0; iSave < 7; iSave++) {
              cVal += D[iSave + 7 * i] * Rhs[iSave];
            }
            Opt[i + 7] = cVal;
            for (k = 0; k < b_i; k++) {
              Opt[i + 7] += U[i + 7 * k] * Rhs[k + 7];
            }
            cVal = Opt[i + 7];
            lambda[iC[i] - 1] = cVal;
            if ((cVal < cMin) && (i + 1 <= nA)) {
              kDrop = i + 1;
              cMin = cVal;
            }
          }
          if (kDrop <= 0) {
            DualFeasible = true;
            for (i = 0; i < 7; i++) {
              x[i] = Opt[i];
            }
          } else {
            status++;
            if (tmp <= 5) {
              i = 5;
            } else {
              i = tmp;
            }
            if (status > i) {
              nA = 0;
              memset(&iA[0], 0, 132U * sizeof(boolean_T));
              memset(&iC[0], 0, 132U * sizeof(int));
              ColdReset = true;
            } else {
              lambda[iC[kDrop - 1] - 1] = 0.0F;
              DropConstraint(kDrop, iA, &nA, iC);
            }
          }
        }
      } else {
        if (nA <= 0) {
          memset(&lambda[0], 0, 132U * sizeof(float));
          for (i = 0; i < 7; i++) {
            cVal = 0.0F;
            for (b_i = 0; b_i < 7; b_i++) {
              cVal += -Hinv[i + 7 * b_i] * f[b_i];
            }
            x[i] = cVal;
          }
        }
        exitg3 = 1;
      }
    } while (exitg3 == 0);
    if (exitg3 == 1) {
      guard1 = true;
    }
  } else {
    for (i = 0; i < 7; i++) {
      cVal = 0.0F;
      for (b_i = 0; b_i < 7; b_i++) {
        cVal += -Hinv[i + 7 * b_i] * f[b_i];
      }
      x[i] = cVal;
    }
    guard1 = true;
  }
  if (guard1) {
    Xnorm0 = b_norm(x);
    exitg2 = false;
    while ((!exitg2) && (status <= 40)) {
      cMin = -1.0E-6F;
      kNext = -1;
      for (i = 0; i < 132; i++) {
        if (!cTolComputed) {
          for (k = 0; k < 7; k++) {
            z[k] = (float)fabs(Ac[i + 132 * k] * x[k]);
          }
          cVal = maximum(z);
          if ((!(cTol[i] >= cVal)) && (!rtIsNaNF(cVal))) {
            cTol[i] = cVal;
          }
        }
        if (!iA[i]) {
          b_Ac = 0.0F;
          for (b_i = 0; b_i < 7; b_i++) {
            b_Ac += Ac[i + 132 * b_i] * x[b_i];
          }
          cVal = (b_Ac - b[i]) / cTol[i];
          if (cVal < cMin) {
            cMin = cVal;
            kNext = i;
          }
        }
      }
      cTolComputed = true;
      if (kNext + 1 <= 0) {
        exitg2 = true;
      } else if (status == 40) {
        status = 0;
        exitg2 = true;
      } else {
        do {
          exitg1 = 0;
          if ((kNext + 1 > 0) && (status <= 40)) {
            guard2 = false;
            if (nA == 0) {
              for (b_i = 0; b_i < 7; b_i++) {
                cVal = 0.0F;
                for (iSave = 0; iSave < 7; iSave++) {
                  cVal += Hinv[b_i + 7 * iSave] * Ac[kNext + 132 * iSave];
                }
                z[b_i] = cVal;
              }
              guard2 = true;
            } else {
              cVal = KWIKfactor(Ac, iC, nA, Linv, RLinv, D, H);
              if (cVal <= 0.0F) {
                status = -2;
                exitg1 = 1;
              } else {
                for (b_i = 0; b_i < 49; b_i++) {
                  U[b_i] = -H[b_i];
                }
                for (b_i = 0; b_i < 7; b_i++) {
                  cVal = 0.0F;
                  for (iSave = 0; iSave < 7; iSave++) {
                    cVal += U[b_i + 7 * iSave] * Ac[kNext + 132 * iSave];
                  }
                  z[b_i] = cVal;
                }
                u = (unsigned int)nA;
                if ((unsigned int)nA > 2147483647U) {
                  u = 2147483647U;
                }
                b_i = (int)u;
                for (i = 0; i < b_i; i++) {
                  b_Ac = 0.0F;
                  for (iSave = 0; iSave < 7; iSave++) {
                    b_Ac += Ac[kNext + 132 * iSave] * D[iSave + 7 * i];
                  }
                  r[i] = b_Ac;
                }
                guard2 = true;
              }
            }
            if (guard2) {
              kDrop = 0;
              t1 = 0.0F;
              ColdReset = true;
              DualFeasible = true;
              if (nA > 0) {
                iSave = 0;
                exitg4 = false;
                while ((!exitg4) && (iSave <= nA - 1)) {
                  if (r[iSave] >= 1.0E-12F) {
                    DualFeasible = false;
                    exitg4 = true;
                  } else {
                    iSave++;
                  }
                }
              }
              if ((nA != 0) && (!DualFeasible)) {
                u = (unsigned int)nA;
                if ((unsigned int)nA > 2147483647U) {
                  u = 2147483647U;
                }
                b_i = (int)u;
                for (i = 0; i < b_i; i++) {
                  cVal = r[i];
                  if (cVal > 1.0E-12F) {
                    cVal = lambda[iC[i] - 1] / cVal;
                    if ((kDrop == 0) || (cVal < rMin)) {
                      rMin = cVal;
                      kDrop = i + 1;
                    }
                  }
                }
                if (kDrop > 0) {
                  t1 = rMin;
                  ColdReset = false;
                }
              }
              cVal = 0.0F;
              for (k = 0; k < 7; k++) {
                cVal += z[k] * Ac[kNext + 132 * k];
              }
              if (cVal <= 0.0F) {
                cVal = 0.0F;
                DualFeasible = true;
              } else {
                b_Ac = 0.0F;
                for (b_i = 0; b_i < 7; b_i++) {
                  b_Ac += Ac[kNext + 132 * b_i] * x[b_i];
                }
                cVal = (b[kNext] - b_Ac) / cVal;
                DualFeasible = false;
              }
              if (ColdReset && DualFeasible) {
                status = -1;
                exitg1 = 1;
              } else {
                if (DualFeasible) {
                  cMin = t1;
                } else if (ColdReset) {
                  cMin = cVal;
                } else if (t1 < cVal) {
                  cMin = t1;
                } else {
                  cMin = cVal;
                }
                u = (unsigned int)nA;
                if ((unsigned int)nA > 2147483647U) {
                  u = 2147483647U;
                }
                b_i = (int)u;
                for (i = 0; i < b_i; i++) {
                  iSave = iC[i];
                  lambda[iSave - 1] -= cMin * r[i];
                  if (lambda[iSave - 1] < 0.0F) {
                    lambda[iSave - 1] = 0.0F;
                  }
                }
                lambda[kNext] += cMin;
                if ((float)fabs(cMin - t1) < 1.1920929E-7F) {
                  DropConstraint(kDrop, iA, &nA, iC);
                }
                if (!DualFeasible) {
                  for (b_i = 0; b_i < 7; b_i++) {
                    x[b_i] += cMin * z[b_i];
                  }
                  if ((float)fabs(cMin - cVal) < 1.1920929E-7F) {
                    if (nA == 7) {
                      status = -1;
                      exitg1 = 1;
                    } else {
                      if (nA > 2147483646) {
                        nA = MAX_int32_T;
                      } else {
                        nA++;
                      }
                      iC[nA - 1] = kNext + 1;
                      i = nA - 1;
                      exitg4 = false;
                      while ((!exitg4) && (i + 1 > 1)) {
                        b_i = iC[i - 1];
                        if (iC[i] > b_i) {
                          exitg4 = true;
                        } else {
                          iSave = iC[i];
                          iC[i] = b_i;
                          iC[i - 1] = iSave;
                          i--;
                        }
                      }
                      iA[kNext] = true;
                      kNext = -1;
                      status++;
                    }
                  } else {
                    status++;
                  }
                } else {
                  status++;
                }
              }
            }
          } else {
            cVal = b_norm(x);
            if ((float)fabs(cVal - Xnorm0) > 0.001F) {
              Xnorm0 = cVal;
              for (k = 0; k < 132; k++) {
                cVal = (float)fabs(b[k]);
                if (cVal >= 1.0F) {
                  cTol[k] = cVal;
                } else {
                  cTol[k] = 1.0F;
                }
              }
              cTolComputed = false;
            }
            exitg1 = 2;
          }
        } while (exitg1 == 0);
        if (exitg1 == 1) {
          exitg2 = true;
        }
      }
    }
  }
  return status;
}

/* End of code generation (qpkwik.c) */
