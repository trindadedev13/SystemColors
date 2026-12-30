#!/system/bin/sh
# oneui_colors v2 - repinta a One UI chamando a funcao da propria Samsung
# (applyWallpaperColor, no servico "overlay")
# Uso (como root):
#   sh oneui_colors.sh ver FF4081       mostra a paleta nova, sem alterar nada
#   sh oneui_colors.sh aplicar FF4081   faz backup e aplica no sistema todo
#   sh oneui_colors.sh restaurar        volta a paleta original
LAST=${LAST:-/data/overlays/wallpapertheme/last_palette.txt}
BKP=${BKP:-/data/adb/oneui_paleta_original.txt}

erro() { echo "ERRO: $1" >&2; exit 1; }

gerar() {
awk -v seed="$1" -v modo="$2" '
function hx(s,  i,v){v=0;s=tolower(s);for(i=1;i<=length(s);i++)v=v*16+index("0123456789abcdef",substr(s,i,1))-1;return v}
function lin(c){c/=255;return c<=0.04045?c/12.92:exp(2.4*log((c+0.055)/1.055))}
function gam(c){if(c<=0.0031308)return c*12.92;return 1.055*exp(log(c)/2.4)-0.055}
function f(t){return t>0.008856452?exp(log(t)/3):t*7.787037+16/116}
function g(t){return t>0.206896552?t*t*t:(t-16/116)/7.787037}
function lab(r,gg,b,  x,y,z){r=lin(r);gg=lin(gg);b=lin(b)
 x=f((0.4124564*r+0.3575761*gg+0.1804375*b)/0.95047);y=f(0.2126729*r+0.7151522*gg+0.0721750*b);z=f((0.0193339*r+0.1191920*gg+0.9503041*b)/1.08883)
 L=116*y-16;A=500*(x-y);B=200*(y-z)}
function rgb(l,a,b,  x,y,z,fy){fy=(l+16)/116;x=0.95047*g(fy+a/500);y=g(fy);z=1.08883*g(fy-b/200)
 R=3.2404542*x-1.5371385*y-0.4985314*z;G=-0.9692660*x+1.8760108*y+0.0415560*z;U=0.0556434*x-0.2040259*y+1.0572252*z
 return R>-0.0005&&R<1.0005&&G>-0.0005&&G<1.0005&&U>-0.0005&&U<1.0005}
function by(c){c=int(gam(c<0?0:(c>1?1:c))*255+0.5);return c<0?0:(c>255?255:c)}
BEGIN{lab(hx(substr(seed,1,2)),hx(substr(seed,3,2)),hx(substr(seed,5,2)))
 H=atan2(B,A);C=sqrt(A*A+B*B)}
{s=s $0}
END{n=0;out="";t=s
 while(match(t,/-?[0-9]+/)){n++;out=out substr(t,1,RSTART-1)
  v=substr(t,RSTART,RLENGTH)+0;t=substr(t,RSTART+RLENGTH);if(v<0)v+=4294967296
  v=v%16777216;r=int(v/65536);gg=int(v/256)%256;b=v%256
  p=int((n-1)/13)
  if(p<3&&v!=0&&v!=16777215){lab(r,gg,b);l=L
   c=(p==0)?C:(p==1?C*0.4:C*0.6);h=H+(p==2?1.0472:0)
   if((n-1)%13==1)c*=0.1; else if((n-1)%13==2)c*=0.25; else if((n-1)%13==3)c*=0.5
   lo=0;hi=c;if(rgb(l,c*cos(h),c*sin(h)))lo=c
   else for(i=0;i<20;i++){m=(lo+hi)/2;if(rgb(l,m*cos(h),m*sin(h)))lo=m;else hi=m}
   rgb(l,lo*cos(h),lo*sin(h));r=by(R);gg=by(G);b=by(U)}
  if(modo=="ver"){printf "\033[48;2;%d;%d;%dm  \033[0m%02x%02x%02x ",r,gg,b,r,gg,b;if(n%13==0)print ""}
  # alfa sempre ff, inteiro com sinal
  out=out sprintf("%d",r*65536+gg*256+b-16777216)}
 if(n!=65)exit 3
 if(modo!="ver")print out t}'
}

# linhas 1-65: paleta Samsung, 66-130: paleta Google, 131: cinza (0/1), 132: @estilo
faixa() { sed -n "$2,$3p" "$1"; }
valido() { [ "$(faixa "$1" 1 130 | grep -Ec '^-?[0-9]+$')" = 130 ]; }
# lista no formato do Parcel: tamanho, depois (tipo 1 = Integer, valor)
lista() { printf 'i32 65'; for v in $(echo "$1" | tr ',' ' '); do printf ' i32 1 i32 %s' "$v"; done; }

conferir() {
  [ "$(id -u)" = 0 ] || erro "rode como root"
  [ -s "$LAST" ] || erro "nao achei $LAST. Aplique uma vez a Paleta de cores nas Configuracoes"
  valido "$LAST" || erro "formato inesperado em $LAST"
  # o servico so aceita chamadas do usuario system (uid 1000)
  [ "$(su 1000 -c 'id -u' 2>/dev/null)" = 1000 ] || erro "o su nao conseguiu virar uid 1000"
  # leitura de teste: os numeros das funcoes mudam entre versoes da One UI
  r=$(su 1000 -c 'service call overlay 28' | tr '\n' ' ')
  echo "$r" | grep -Eq '00000000 00000041 00000001' || erro "esta One UI usa outra numeracao, nada foi alterado: $(echo "$r" | cut -c1-160)"
}

# $1 paleta Samsung, $2 paleta Google, $3 cinza, $4 estilo
enviar() {
  n1=$(echo "$1" | grep -oE -- '-?[0-9]+' | wc -l); n2=$(echo "$2" | grep -oE -- '-?[0-9]+' | wc -l)
  [ "$n1" -eq 65 ] && [ "$n2" -eq 65 ] || erro "paleta incompleta, nada foi alterado"
  args="$(lista "$1") $(lista "$2") i32 $3"
  if [ -n "$4" ]; then su 1000 -c "service call overlay 26 $args s16 $4"
  else su 1000 -c "service call overlay 25 $args"; fi
  quer=$(echo "$1" | grep -oE -- '-?[0-9]+' | tr '\n' ' ')
  i=0; tem=
  while [ $i -lt 15 ]; do
    tem=$(faixa "$LAST" 1 65 | tr '\n' ' '); [ "$quer" = "$tem" ] && return 0
    sleep 1; i=$((i+1))
  done
  erro "a chamada foi feita, mas a paleta nao mudou. Veja: logcat -d | grep SWT_"
}

cor=$(echo "$2" | tr -d '#')
case "$1" in ver|aplicar)
  echo "$cor" | grep -Eq '^[0-9A-Fa-f]{6}$' || erro "cor invalida, use por exemplo FF4081" ;;
esac
case "$1" in
ver)
  f=$LAST; [ -s "$BKP" ] && f=$BKP
  valido "$f" || erro "nao consegui ler a paleta em $f"
  faixa "$f" 1 65 | sed 's/$/,/' | gerar "$cor" ver || erro "nao consegui gerar a paleta" ;;
aplicar)
  conferir
  if [ ! -s "$BKP" ]; then cp "$LAST" "$BKP" && valido "$BKP" || erro "nao consegui salvar o backup"; fi
  novo=$(faixa "$BKP" 1 65 | sed 's/$/,/' | gerar "$cor" aplicar) || erro "nao consegui gerar a paleta"
  enviar "$novo" "$novo" 0 ""
  echo "Pronto. Paleta aplicada. Backup da original em $BKP" ;;
restaurar)
  conferir
  valido "$BKP" || erro "nao ha backup valido em $BKP"
  est=$(sed -n '132p' "$BKP" | tr -d '@ '); echo "$est" | grep -Eq '^[A-Za-z0-9_]*$' || erro "estilo inesperado: $est"
  g=$(sed -n '131p' "$BKP" | tr -cd '01'); 
  enviar "$(faixa "$BKP" 1 65)" "$(faixa "$BKP" 66 130)" "${g:-0}" "$est" && rm "$BKP"
  echo "Paleta original restaurada." ;;
*) sed -n '2,7p' "$0" ;;
esac
