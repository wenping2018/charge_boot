include(${GBB_CUST_DEFINE_DIR}/common/version_pub/product_config_version.cmake)

set(CHG_BOOT_DIR ${HIBOOT_TTP_DRIVE_PATH}/mbb_fastboot/charge_boot)

add_definitions(-D__FASTBOOT__)


list(APPEND hiboot_inc
    ${CHG_BOOT_DIR}
    ${CHG_BOOT_DIR}/platform
    ${CHG_BOOT_DIR}/charger_ic
    ${CHG_BOOT_DIR}/coulometer
    ${CHG_BOOT_DIR}/ext
    ${CHG_BOOT_DIR}/wireless
)

list(APPEND hiboot_c_srcs
    ${CHG_BOOT_DIR}/boot_charge.c
    ${CHG_BOOT_DIR}/chg_config.c
    ${CHG_BOOT_DIR}/charger_ic/charging_chip.c
    ${CHG_BOOT_DIR}/platform/platform_gen.c
    ${CHG_BOOT_DIR}/charger_ic/SC89601D/SC89601D.c
    ${CHG_BOOT_DIR}/charger_ic/SGM41513/SGM41513.c
)


list(APPEND hiboot_inc
    ${CHG_BOOT_DIR}/platform/platform_balong
)
list(APPEND hiboot_c_srcs
    ${CHG_BOOT_DIR}/platform/platform_balong/moses.c
)