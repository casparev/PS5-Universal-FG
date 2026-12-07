# Test 009 — native title registration

Package: PS5-UFG Compute 01.000.008, PPSA99276, CI run 47805738858, artifact 16055160441. Build and bundle checks passed.

Owner report: ShadowMountPlus displayed the installation-start notification, but installation did not complete and the app did not appear on the home screen. No launch, compute result, or notification from UFG observed. Hardware compute remains untested.

## Investigation
The staging recipe omits sce_sys/icon0.png and uses attribute3=0, whereas the upstream VulkanTemplate metadata uses attribute3=524352. These are differences, not proven causes. Do not change memory or display settings to troubleshoot registration. Exact FSR4 release metadata not yet obtained.

Read-only next step: retrieve /data/shadowmount/debug.log via the user's existing file transfer method, especially PPSA99276 and any registration error. Verify actual uploaded directory layout and files. Upstream documentation: https://github.com/drakmor/ShadowMountPlus#troubleshooting . Do not delete system database entries, game saves, or repeatedly attempt registration. No new build until the registration failure is understood.
