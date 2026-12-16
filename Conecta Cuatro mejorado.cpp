// CONECTA CUATRO - Campeonato de tres partidas
// Programacion I. C++98 y Windows (Dev-C++).
#include <cstdlib>
#include <ctime>
#include <string>
#include <sstream>
using namespace std;

const int FILAS = 6, COLUMNAS = 7, META = 4, PARTIDAS = 3;

// 1. POO: cada jugador conserva sus estadisticas.
class Jugador
{
private:
    string nombre;
    int victorias, puntos;
public:
    Jugador() { reiniciar("Jugador"); }
    void reiniciar(string n) { nombre=n; victorias=0; puntos=0; }
    void ganar() { victorias++; puntos+=3; }
    void empatar() { puntos++; }
    string getNombre() const { return nombre; }
    int getVictorias() const { return victorias; }
    int getPuntos() const { return puntos; }
};

// 2. Logica del juego: no depende de la interfaz grafica.
class Juego
{
private:
    int matriz[FILAS][COLUMNAS]; // 0 libre, 1 rojo, 2 amarillo
    Jugador jugadores[2];      // vector de objetos
    int resultados[PARTIDAS]; // 0 empate, 1 o 2 ganador
    int turno, ronda, terminadas, ganador;
    bool computadora, fin;

    // Busca META fichas consecutivas en una direccion.
    bool buscar(int df, int dc) const
    {
        for(int f=0; f<FILAS; f++)
            for(int c=0; c<COLUMNAS; c++)
            {
                int ficha=matriz[f][c];
                if(ficha==0) continue;
                int finalF=f+(META-1)*df, finalC=c+(META-1)*dc;
                if(finalF<0 || finalF>=FILAS || finalC<0 || finalC>=COLUMNAS)
                    continue;
                int k=1;
                while(k<META && matriz[f+k*df][c+k*dc]==ficha) k++;
                if(k==META) return true;
            }
        return false;
    }
public:
    Juego() { nuevoCampeonato(false); }
    void cargarMatriz()
    {
        for(int f=0; f<FILAS; f++)
            for(int c=0; c<COLUMNAS; c++) matriz[f][c]=0;
        turno=(ronda%2==1)?1:2; // alternar quien empieza
        ganador=0; fin=false;
    }
    void nuevoCampeonato(bool modo)
    {
        computadora=modo; ronda=1; terminadas=0;
        jugadores[0].reiniciar("Jugador 1");
        jugadores[1].reiniciar(modo?"Computadora":"Jugador 2");
        for(int i=0;i<PARTIDAS;i++) resultados[i]=-1;
        cargarMatriz();
    }
    bool verificarHorizontal() const { return buscar(0,1); }
    bool verificarVertical() const { return buscar(1,0); }
    bool verificarDiagonal() const { return buscar(1,1)||buscar(1,-1); }
    bool verificarEmpate() const
    {
        for(int c=0;c<COLUMNAS;c++) if(matriz[0][c]==0) return false;
        return true;
    }
    bool columnaLibre(int c) const
    { return c>=0 && c<COLUMNAS && matriz[0][c]==0; }
    void cambiarTurno() { turno=3-turno; }
    bool colocarFicha(int c)
    {
        if(fin || !columnaLibre(c)) return false;
        // La ficha cae hasta la ultima fila libre.
        int f=FILAS-1;
        while(matriz[f][c]!=0) f--;
        matriz[f][c]=turno;
        if(verificarHorizontal() || verificarVertical() || verificarDiagonal())
        {
            ganador=turno; fin=true;
            Jugador *actual=&jugadores[turno-1]; // puntero a un objeto
            actual->ganar();
        }
        else if(verificarEmpate())
        {
            fin=true; ganador=0;
            jugadores[0].empatar(); jugadores[1].empatar();
        }
        if(fin) { resultados[terminadas]=ganador; terminadas++; }
        else cambiarTurno();
        return true;
    }
    void jugarComputadora()
    {
        if(fin || !computadora || turno!=2) return;
        int libres[COLUMNAS], n=0;
        for(int c=0;c<COLUMNAS;c++)
            if(columnaLibre(c)) { libres[n]=c; n++; }
        if(n>0) colocarFicha(libres[rand()%n]);
    }
    bool siguientePartida()
    {
        if(!fin || terminadas>=PARTIDAS) return false;
        ronda++; cargarMatriz(); return true;
    }
    // Ordenamiento burbuja: ordenar indices sin cambiar las fichas.
    void ordenarPuntuaciones(int orden[2]) const
    {
        orden[0]=0; orden[1]=1;
        for(int i=0;i<2-1;i++)
            for(int j=0;j<2-1-i;j++)
                if(jugadores[orden[j]].getPuntos()<jugadores[orden[j+1]].getPuntos())
                { int aux=orden[j]; orden[j]=orden[j+1]; orden[j+1]=aux; }
    }
    int getCasilla(int f,int c) const { return matriz[f][c]; }
    int getTurno() const { return turno; }
    int getRonda() const { return ronda; }
    int getGanador() const { return ganador; }
    int getResultado(int i) const { return resultados[i]; }
    bool terminado() const { return fin; }
    bool campeonatoTerminado() const { return terminadas==PARTIDAS; }
    bool modoCPU() const { return computadora; }
    const Jugador& getJugador(int i) const { return jugadores[i]; }
};

#ifndef PRUEBA_LOGICA
// 3. Interfaz grafica de Windows. Solo dibuja y recibe eventos.
#include <windows.h>
Juego juego;
const int X=30,Y=100,LADO=65;
const int ANCHO=790, ALTO=565;
const int ID_DOS=101, ID_CPU=102, ID_SIG=103, ID_REGLAS=104;
const int ESPERA_CPU = 3000; // milisegundos
const UINT_PTR ID_TIMER_CPU = 1;
HWND botonSiguiente;
string aviso;
string numero(int n) { ostringstream s; s<<n; return s.str(); }
void texto(HDC dc,int x,int y,string s,COLORREF color,int tam=19,bool negrita=false)
{
    HFONT fuente=CreateFontA(-tam,0,0,0,negrita?FW_BOLD:FW_NORMAL,0,0,0,
        DEFAULT_CHARSET,0,0,0,0,"Segoe UI");
    HGDIOBJ anterior=SelectObject(dc,fuente);
    SetBkMode(dc,TRANSPARENT); SetTextColor(dc,color);
    TextOutA(dc,x,y,s.c_str(),(int)s.size());
    SelectObject(dc,anterior); DeleteObject(fuente);
}
void rectangulo(HDC dc,int x,int y,int w,int h,COLORREF color)
{
    RECT r={x,y,x+w,y+h}; HBRUSH b=CreateSolidBrush(color);
    FillRect(dc,&r,b); DeleteObject(b);
}
void circulo(HDC dc,int x,int y,int radio,COLORREF color)
{
    HBRUSH b=CreateSolidBrush(color);
    HGDIOBJ viejo=SelectObject(dc,b), pluma=SelectObject(dc,GetStockObject(NULL_PEN));
    Ellipse(dc,x-radio,y-radio,x+radio,y+radio);
    SelectObject(dc,pluma); SelectObject(dc,viejo); DeleteObject(b);
}
COLORREF colorFicha(int ficha)
{
    if(ficha==1) return RGB(241,83,82);
    if(ficha==2) return RGB(255,207,63);
    return RGB(19,42,78);
}
string estado()
{
    if(juego.campeonatoTerminado())
    {
        int a=juego.getJugador(0).getPuntos(), b=juego.getJugador(1).getPuntos();
        if(a==b) return "Campeonato empatado";
        return "Campeon: "+juego.getJugador(a>b?0:1).getNombre();
    }
    if(juego.terminado())
    {
        if(juego.getGanador()==0) return "Partida empatada";
        return "Gano: "+juego.getJugador(juego.getGanador()-1).getNombre();
    }
    return "Turno: "+juego.getJugador(juego.getTurno()-1).getNombre();
}
void dibujar(HDC dc)
{
    COLORREF blanco=RGB(240,245,255), gris=RGB(170,188,211);
    rectangulo(dc,0,0,ANCHO,ALTO,RGB(15,26,46));
    texto(dc,30,15,"CONECTA CUATRO",blanco,30,true);
    texto(dc,30,53,estado(),juego.terminado()?blanco:colorFicha(juego.getTurno()),22,true);
    rectangulo(dc,X,Y,COLUMNAS*LADO,FILAS*LADO,RGB(37,87,181));
    for(int c=0;c<COLUMNAS;c++) texto(dc,X+c*LADO+27,Y-22,numero(c+1),gris,17);
    for(int f=0;f<FILAS;f++)
        for(int c=0;c<COLUMNAS;c++)
            circulo(dc,X+c*LADO+LADO/2,Y+f*LADO+LADO/2,26,colorFicha(juego.getCasilla(f,c)));
    rectangulo(dc,505,100,255,390,RGB(29,45,70));
    texto(dc,520,113,"CAMPEONATO",blanco,22,true);
    texto(dc,520,145,"Partida "+numero(juego.getRonda())+" de "+numero(PARTIDAS),gris);
    for(int i=0;i<2;i++)
    {
        const Jugador& j=juego.getJugador(i);
        texto(dc,520,182+i*67,j.getNombre(),colorFicha(i+1),20,true);
        texto(dc,520,207+i*67,"Victorias: "+numero(j.getVictorias())+"  Pts: "+numero(j.getPuntos()),blanco,17);
    }
    texto(dc,520,320,"Ranking por puntos",blanco,20,true);
    int orden[2]; juego.ordenarPuntuaciones(orden);
    for(int i=0;i<2;i++) texto(dc,520,350+i*25,numero(i+1)+". "+juego.getJugador(orden[i]).getNombre(),gris,17);
    for(int i=0;i<PARTIDAS;i++)
    {
        int r=juego.getResultado(i);
        string s=r<0?"Pendiente":r==0?"Empate":juego.getJugador(r-1).getNombre();
        texto(dc,520,405+i*23,numero(i+1)+": "+s,blanco,16);
    }
    texto(dc,30,497,aviso.empty()?"Haz clic en una columna o pulsa 1 a 7.":aviso,gris,16);
}
void actualizar(HWND h)
{
    EnableWindow(botonSiguiente,juego.terminado()&&!juego.campeonatoTerminado());
    InvalidateRect(h,NULL,FALSE);
}
// Programa el turno de la computadora sin bloquear la ventana.
void esperarComputadora(HWND h)
{
    KillTimer(h,ID_TIMER_CPU);
    if(juego.modoCPU() && juego.getTurno()==2 && !juego.terminado())
    {
        aviso="La computadora esta pensando...";
        if(!SetTimer(h,ID_TIMER_CPU,ESPERA_CPU,NULL))
        {
            juego.jugarComputadora();
            aviso="";
        }
    }
    actualizar(h);
}
void jugar(HWND h,int c)
{
    if(juego.terminado()) return;
    if(juego.modoCPU() && juego.getTurno()==2) return;
    if(juego.colocarFicha(c)) { aviso=""; esperarComputadora(h); }
    else aviso="Columna llena o invalida. Elige otra.";
    actualizar(h);
}
void nuevo(HWND h,bool cpu)
{
    if(MessageBoxA(h,"Se borraran los resultados actuales. Continuar?","Nuevo campeonato",MB_YESNO|MB_ICONQUESTION)!=IDYES) return;
    KillTimer(h,ID_TIMER_CPU);
    juego.nuevoCampeonato(cpu); aviso=""; actualizar(h);
}
LRESULT CALLBACK Ventana(HWND h,UINT msg,WPARAM w,LPARAM l)
{
    switch(msg)
    {
    case WM_CREATE:
        CreateWindowA("BUTTON","Dos jugadores",WS_CHILD|WS_VISIBLE,30,530,155,28,h,(HMENU)ID_DOS,NULL,NULL);
        CreateWindowA("BUTTON","Contra computadora",WS_CHILD|WS_VISIBLE,195,530,170,28,h,(HMENU)ID_CPU,NULL,NULL);
        botonSiguiente=CreateWindowA("BUTTON","Siguiente partida",WS_CHILD|WS_VISIBLE,375,530,175,28,h,(HMENU)ID_SIG,NULL,NULL);
        CreateWindowA("BUTTON","Reglas",WS_CHILD|WS_VISIBLE,560,530,100,28,h,(HMENU)ID_REGLAS,NULL,NULL);
        EnableWindow(botonSiguiente,FALSE); return 0;
    case WM_PAINT:
        {
            PAINTSTRUCT ps; HDC dc=BeginPaint(h,&ps);
            HDC mem=CreateCompatibleDC(dc); HBITMAP bmp=CreateCompatibleBitmap(dc,ANCHO,ALTO);
            HGDIOBJ viejo=SelectObject(mem,bmp); dibujar(mem);
            BitBlt(dc,0,0,ANCHO,ALTO,mem,0,0,SRCCOPY);
            SelectObject(mem,viejo); DeleteObject(bmp); DeleteDC(mem); EndPaint(h,&ps);
        } return 0;
    case WM_LBUTTONDOWN:
        {
            int x=LOWORD(l), y=HIWORD(l);
            if(x>=X && x<X+COLUMNAS*LADO && y>=Y-25 && y<Y+FILAS*LADO) jugar(h,(x-X)/LADO);
            SetFocus(h);
        } return 0;
    case WM_KEYDOWN:
        if(w>='1' && w<='7') jugar(h,(int)w-'1');
        return 0;
    case WM_COMMAND:
        switch(LOWORD(w))
        {
        case ID_DOS: nuevo(h,false); break;
        case ID_CPU: nuevo(h,true); break;
        case ID_SIG: if(juego.siguientePartida()) { aviso=""; esperarComputadora(h); actualizar(h); } break;
        case ID_REGLAS: MessageBoxA(h,"Coloca una ficha por turno. Conecta cuatro en horizontal, vertical o diagonal.\nTres partidas: victoria 3 puntos, empate 1 punto para cada jugador.\nGana el campeonato quien tenga mas puntos. Si son iguales, empate.\nLa computadora elige una columna libre al azar.","Reglas",MB_OK); break;
        }
        SetFocus(h); return 0;
    case WM_TIMER:
        if(w==ID_TIMER_CPU)
        {
            KillTimer(h,ID_TIMER_CPU); // ejecutar una sola vez
            juego.jugarComputadora();
            aviso=""; actualizar(h);
        }
        return 0;
    case WM_DESTROY: KillTimer(h,ID_TIMER_CPU); PostQuitMessage(0); return 0;
    }
    return DefWindowProcA(h,msg,w,l);
}
int WINAPI WinMain(HINSTANCE instancia,HINSTANCE,LPSTR,int mostrar)
{
    srand((unsigned)time(NULL));
    WNDCLASSA wc={}; wc.lpfnWndProc=Ventana; wc.hInstance=instancia;
    wc.lpszClassName="ConectaCuatro"; wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    if(!RegisterClassA(&wc)) return 1;
    DWORD estilo=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    RECT r={0,0,ANCHO,ALTO}; AdjustWindowRect(&r,estilo,FALSE);
    HWND h=CreateWindowA(wc.lpszClassName,"Conecta Cuatro - Campeonato",estilo,
        CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,NULL,NULL,instancia,NULL);
    if(!h) return 1;
    ShowWindow(h,mostrar); UpdateWindow(h);
    MSG msg; while(GetMessageA(&msg,NULL,0,0)>0) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    return 0;
}
#endif
