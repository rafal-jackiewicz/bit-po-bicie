/* Rozdział 52.4: rejestry czujnika ciśnienia i temperatury BMP280 przepisane z noty
   katalogowej (Bosch BST-BMP280-DS001, wydanie 1.26): tabela 18 – mapa pamięci,
   tabele 19–23 – pola rejestrów, tabela 13 – czasy pomiaru, tabela 17 – kalibracja. */
#ifndef BMP280_REJ_H
#define BMP280_REJ_H

/* adresy układu na magistrali I2C: wybiera je stan wyprowadzenia SDO */
#define BMP280_ADRES_SDO_0      0x76U
#define BMP280_ADRES_SDO_1      0x77U

/* adresy rejestrów */
#define BMP280_KALIBRACJA       0x88U   /* calib00..calib23: 12 liczb 16-bitowych, mł. bajt 1. */
#define BMP280_ID               0xD0U   /* tylko odczyt */
#define BMP280_RESET            0xE0U   /* tylko zapis */
#define BMP280_STATUS           0xF3U   /* tylko odczyt */
#define BMP280_CTRL_MEAS        0xF4U
#define BMP280_CONFIG           0xF5U
#define BMP280_DANE             0xF7U   /* press_msb, _lsb, _xlsb, temp_msb, _lsb, _xlsb */

#define BMP280_KALIBRACJA_N     24U     /* bajtów kalibracji */
#define BMP280_DANE_N           6U      /* bajtów wyniku: ciśnienie i temperatura */

/* wartości stałe */
#define BMP280_ID_WARTOSC       0x58U   /* rejestr id układu BMP280 */
#define BME280_ID_WARTOSC       0x60U   /* układ BME280: te same rejestry ciśnienia i temperatury */
#define BMP280_RESET_SLOWO      0xB6U   /* tylko ten zapis do rejestru reset coś robi */
#define BMP280_POMINIETY        0x80000UL       /* wynik, gdy pomiar był wyłączony */

/* rejestr status (0xF3) */
#define BMP280_STATUS_MEASURING 0x08U   /* bit 3: trwa pomiar */
#define BMP280_STATUS_IM_UPDATE 0x01U   /* bit 0: układ kopiuje kalibrację z pamięci trwałej */

/* rejestr ctrl_meas (0xF4): osrs_t[7:5], osrs_p[4:2], mode[1:0] */
#define BMP280_OSRS_T_POZ       5U
#define BMP280_OSRS_T_MASKA     0xE0U
#define BMP280_OSRS_P_POZ       2U
#define BMP280_OSRS_P_MASKA     0x1CU
#define BMP280_MODE_MASKA       0x03U
#define BMP280_MODE_SEN         0x00U   /* sleep */
#define BMP280_MODE_JEDEN       0x01U   /* forced: jeden pomiar i powrót do snu */
#define BMP280_MODE_CIAGLY      0x03U   /* normal */

/* wartości pól osrs_t i osrs_p: krotność nadpróbkowania */
#define BMP280_OSRS_BRAK        0U      /* pomiar pominięty */
#define BMP280_OSRS_X1          1U
#define BMP280_OSRS_X2          2U
#define BMP280_OSRS_X4          3U
#define BMP280_OSRS_X8          4U
#define BMP280_OSRS_X16         5U

/* rejestr config (0xF5): t_sb[7:5], filter[4:2], spi3w_en[0]; bit 1 nie jest opisany */
#define BMP280_T_SB_POZ         5U
#define BMP280_T_SB_MASKA       0xE0U
#define BMP280_FILTR_POZ        2U
#define BMP280_FILTR_MASKA      0x1CU
#define BMP280_SPI3W            0x01U

/* wartości pola filter: współczynnik filtru */
#define BMP280_FILTR_BRAK       0U
#define BMP280_FILTR_2          1U
#define BMP280_FILTR_4          2U
#define BMP280_FILTR_8          3U
#define BMP280_FILTR_16         4U

/* Wartość rejestru ctrl_meas złożona z trzech pól (-> 13.5). */
#define BMP280_CTRL(osrs_t, osrs_p, mode)                                               \
    ((uint8_t)((((unsigned)(osrs_t) << BMP280_OSRS_T_POZ) & BMP280_OSRS_T_MASKA) |      \
               (((unsigned)(osrs_p) << BMP280_OSRS_P_POZ) & BMP280_OSRS_P_MASKA) |      \
               ((unsigned)(mode) & BMP280_MODE_MASKA)))

/* SPI: bit 7 adresu rejestru zastępuje bit kierunku (1 = odczyt, 0 = zapis). */
#define BMP280_SPI_ODCZYT(rej)  ((uint8_t)((rej) | 0x80U))
#define BMP280_SPI_ZAPIS(rej)   ((uint8_t)((rej) & 0x7FU))

/* czasy z noty, zaokrąglone w górę do pełnych milisekund */
#define BMP280_START_MS         2U      /* od zasilania albo resetu do pierwszej wymiany */

#endif
