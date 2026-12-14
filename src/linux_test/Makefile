CC ?= gcc
CFLAGS ?= -Wall -Wextra -Werror -O2 -std=c11 -I../hci -I../transport -I../hal -I../chipset -I../l2cap -I../hid -I../manager -I../ble

TARGETS := hci_probe test_usb_transport usbdevfs_probe test_l2cap_ds4 ds4_live test_manager_ui test_phase1 test_pair_session test_transport_session test_pad_inject test_chipset test_xbox_ble test_smp_sc test_smp_sc_handshake

all: $(TARGETS)

hci_probe: main.c ../hci/hci_core.c ../hci/hci_core.h
	$(CC) $(CFLAGS) main.c ../hci/hci_core.c -o hci_probe

test_usb_transport: test_usb_transport.c ../transport/bt_usb_transport.c ../transport/bt_usb_transport.h ../hci/hci_core.c ../hci/hci_core.h ../hci/hci_le.c ../hci/hci_le.h ../hal/xbox360_usbd.h
	$(CC) $(CFLAGS) test_usb_transport.c ../transport/bt_usb_transport.c ../hci/hci_core.c ../hci/hci_le.c -o test_usb_transport

usbdevfs_probe: usbdevfs_probe.c ../transport/bt_usb_transport.c ../transport/bt_usb_transport.h ../hci/hci_core.c ../hci/hci_core.h ../hci/hci_le.c ../hci/hci_le.h ../chipset/rtl8761b.c ../chipset/rtl8761b.h ../chipset/bt_chipset.c ../chipset/bt_chipset.h ../hal/xbox360_usbd.h
	$(CC) $(CFLAGS) usbdevfs_probe.c ../transport/bt_usb_transport.c ../hci/hci_core.c ../hci/hci_le.c ../chipset/rtl8761b.c ../chipset/bt_chipset.c -o usbdevfs_probe

test_l2cap_ds4: test_l2cap_ds4.c ../l2cap/l2cap.c ../l2cap/l2cap.h ../hid/ds4_bt.c ../hid/ds4_bt.h ../hid/ds5_bt.c ../hid/ds5_bt.h ../chipset/rtl8761b.c ../chipset/rtl8761b.h ../hci/hci_core.c ../hci/hci_core.h
	$(CC) $(CFLAGS) test_l2cap_ds4.c ../l2cap/l2cap.c ../hid/ds4_bt.c ../hid/ds5_bt.c ../chipset/rtl8761b.c ../hci/hci_core.c -o test_l2cap_ds4

ds4_live: ds4_live.c ../l2cap/l2cap.c ../l2cap/l2cap.h ../hid/ds4_bt.c ../hid/ds4_bt.h ../transport/bt_usb_transport.c ../transport/bt_usb_transport.h ../hci/hci_core.c ../hci/hci_core.h ../hci/hci_le.c ../hci/hci_le.h
	$(CC) $(CFLAGS) ds4_live.c ../l2cap/l2cap.c ../hid/ds4_bt.c ../transport/bt_usb_transport.c ../hci/hci_core.c ../hci/hci_le.c -o ds4_live

test_manager_ui: test_manager_ui.c ../manager/bt_manager.c ../manager/bt_manager.h ../manager/bt_phase1.c ../manager/bt_phase1.h ../manager/bt_i18n.c ../manager/bt_i18n.h ../hid/ds4_bt.c ../hid/ds4_bt.h ../hci/hci_core.c ../hci/hci_core.h
	$(CC) $(CFLAGS) test_manager_ui.c ../manager/bt_manager.c ../manager/bt_phase1.c ../manager/bt_i18n.c ../hid/ds4_bt.c ../hci/hci_core.c -o test_manager_ui

test_phase1: test_phase1.c ../manager/bt_phase1.c ../manager/bt_phase1.h ../manager/bt_i18n.c ../manager/bt_i18n.h
	$(CC) $(CFLAGS) test_phase1.c ../manager/bt_phase1.c ../manager/bt_i18n.c -o test_phase1

test_pair_session: test_pair_session.c ../manager/bt_pair_session.c ../manager/bt_pair_session.h ../manager/bt_manager.c ../manager/bt_manager.h ../manager/bt_phase1.c ../manager/bt_phase1.h ../manager/bt_i18n.c ../manager/bt_i18n.h ../hid/ds4_bt.c ../hid/ds4_bt.h ../hid/ds5_bt.c ../hid/ds5_bt.h ../hid/xbox_bt.c ../hid/xbox_bt.h ../hci/hci_core.c ../hci/hci_core.h ../hci/hci_le.c ../hci/hci_le.h
	$(CC) $(CFLAGS) test_pair_session.c ../manager/bt_pair_session.c ../manager/bt_manager.c ../manager/bt_phase1.c ../manager/bt_i18n.c ../hid/ds4_bt.c ../hid/ds5_bt.c ../hid/xbox_bt.c ../hci/hci_core.c ../hci/hci_le.c -o test_pair_session

test_transport_session: test_transport_session.c ../transport/bt_usb_transport.c ../transport/bt_usb_transport.h ../hci/hci_core.c ../hci/hci_core.h ../hci/hci_le.c ../hci/hci_le.h
	$(CC) $(CFLAGS) test_transport_session.c ../transport/bt_usb_transport.c ../hci/hci_core.c ../hci/hci_le.c -o test_transport_session

test_pad_inject: test_pad_inject.c ../plugin/ppc_detour.c ../plugin/ppc_detour.h ../hid/x360_pad_inject.c ../hid/x360_pad_inject.h ../hid/ds4_bt.c ../hid/ds4_bt.h ../manager/bt_phase1.c ../manager/bt_phase1.h ../manager/bt_i18n.c ../manager/bt_i18n.h
	$(CC) $(CFLAGS) test_pad_inject.c ../plugin/ppc_detour.c ../hid/x360_pad_inject.c ../hid/ds4_bt.c ../manager/bt_phase1.c ../manager/bt_i18n.c -o test_pad_inject

test_chipset: test_chipset.c ../chipset/bt_chipset.c ../chipset/bt_chipset.h ../transport/bt_usb_transport.c ../transport/bt_usb_transport.h ../hci/hci_core.c ../hci/hci_core.h ../hci/hci_le.c ../hci/hci_le.h
	$(CC) $(CFLAGS) test_chipset.c ../chipset/bt_chipset.c ../transport/bt_usb_transport.c ../hci/hci_core.c ../hci/hci_le.c -o test_chipset

test_xbox_ble: test_xbox_ble.c ../hid/xbox_bt.c ../hid/xbox_bt.h ../hid/ds4_bt.c ../hid/ds4_bt.h ../hci/hci_le.c ../hci/hci_le.h ../hci/hci_core.c ../hci/hci_core.h ../ble/ble_smp.c ../ble/ble_smp.h ../ble/ble_smp_sc.c ../ble/ble_smp_sc.h ../ble/ble_hogp.c ../ble/ble_hogp.h ../manager/bt_manager.c ../manager/bt_manager.h ../manager/bt_phase1.c ../manager/bt_phase1.h ../manager/bt_i18n.c ../manager/bt_i18n.h
	$(CC) $(CFLAGS) test_xbox_ble.c ../hid/xbox_bt.c ../hid/ds4_bt.c ../hci/hci_le.c ../hci/hci_core.c ../ble/ble_smp.c ../ble/ble_smp_sc.c ../ble/ble_hogp.c ../manager/bt_manager.c ../manager/bt_phase1.c ../manager/bt_i18n.c -o test_xbox_ble

test_smp_sc: test_smp_sc.c ../ble/ble_smp_sc.c ../ble/ble_smp_sc.h ../ble/ble_smp.c ../ble/ble_smp.h
	$(CC) $(CFLAGS) test_smp_sc.c ../ble/ble_smp_sc.c ../ble/ble_smp.c -o test_smp_sc

test_smp_sc_handshake: test_smp_sc_handshake.c ../ble/ble_smp.c ../ble/ble_smp.h ../ble/ble_smp_sc.c ../ble/ble_smp_sc.h
	$(CC) $(CFLAGS) test_smp_sc_handshake.c ../ble/ble_smp.c ../ble/ble_smp_sc.c -o test_smp_sc_handshake

test: test_usb_transport test_l2cap_ds4 test_manager_ui test_phase1 test_pair_session test_transport_session test_pad_inject test_chipset test_xbox_ble test_smp_sc test_smp_sc_handshake
	./test_usb_transport
	./test_l2cap_ds4
	./test_manager_ui
	./test_phase1
	./test_pair_session
	./test_transport_session
	./test_pad_inject
	./test_chipset
	./test_xbox_ble
	./test_smp_sc
	./test_smp_sc_handshake

clean:
	rm -f $(TARGETS)

.PHONY: all test clean
