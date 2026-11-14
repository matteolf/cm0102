; The runtime keeps the legacy filename for compatibility. Its pixels must
; always come from Gold branding, never from the inherited base AppImage.
!ifndef GOLD_BRANDING_INCLUDED
!define GOLD_BRANDING_INCLUDED
!macro InstallGoldBranding
 SetOutPath "$INSTDIR\game\Data"
 File "/oname=bosman_logo.rgn" "../assets/gold-intro.rgn"
!macroend
!endif
