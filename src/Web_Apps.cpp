const char *WIFI_SSID = "iPhone";
const char *WIFI_PASS = "formula 1";

#include <Web_Apps.hpp>
#include <Threshold_HSV.hpp>

static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html><html><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>HSV Tuner 3 Warna</title>
<style>
body{font-family:sans-serif;max-width:640px;margin:8px auto;padding:0 8px}
img{width:100%;image-rendering:pixelated;background:#000}
label{display:block;margin-top:6px;font-size:14px}
input[type=range]{width:100%}
select{font-size:15px}
#st{font-size:14px;margin-top:4px;line-height:1.5}
pre{background:#eee;padding:8px;font-size:13px;overflow:auto}
</style></head><body>
<h3>ESP32 HSV Tuner: Merah / Kuning / Hijau</h3>
<img id="v"><div id="st">...</div>
<label>Tampilan
<select id="view"><option value="0">Asli</option><option value="1" selected>Overlay (semua warna)</option><option value="2">Mask berwarna</option></select>
</label>
<label>Warna yang di-tuning
<select id="col"><option value="0">Merah</option><option value="1">Kuning</option><option value="2">Hijau</option></select>
</label>
<div id="sl"></div>
<pre id="out"></pre>
<script>
const NM=['Merah','Kuning','Hijau'];
const R=[[170,10,110,255,60,255],[20,35,100,255,100,255],[40,85,90,255,120,255]];
const K=['hmin','hmax','smin','smax','vmin','vmax'];
const SL=[['hmin','H min',0,179],['hmax','H max',0,179],['smin','S min',0,255],['smax','S max',0,255],['vmin','V min',0,255],['vmax','V max',0,255]];
const CAM=[['aec','Eksposur (AEC)',0,1200,600],['gain','Gain',0,30,10]];
let sel=0;
const $=id=>document.getElementById(id);
const row=(a,val)=>'<label>'+a[1]+': <b id="'+a[0]+'v">'+val+'</b><input type="range" id="'+a[0]+'" min="'+a[2]+'" max="'+a[3]+'" value="'+val+'"></label>';
$('sl').innerHTML=SL.map((a,i)=>row(a,R[0][i])).join('')+CAM.map(a=>row(a,a[4])).join('')+'<label><input type="checkbox" id="awb" checked> Auto white balance</label>';
function lab(){
  SL.concat(CAM).forEach(a=>$(a[0]+'v').textContent=$(a[0]).value);
  $('out').textContent='static HsvRange g_rng[3] = {  // merah, kuning, hijau\n'+R.map(r=>'  {'+r.join(', ')+'}').join(',\n')+'\n};';
}
function sendC(i){fetch('/set?c='+i+'&'+K.map((k,j)=>k+'='+R[i][j]).join('&'));}
function sendCam(){fetch('/set?aec='+$('aec').value+'&gain='+$('gain').value+'&view='+$('view').value+'&awb='+($('awb').checked?1:0));}
function load(){SL.forEach((a,i)=>$(a[0]).value=R[sel][i]);lab();}
SL.forEach((a,i)=>{$(a[0]).oninput=()=>{R[sel][i]=+$(a[0]).value;lab();};$(a[0]).onchange=()=>sendC(sel);});
CAM.forEach(a=>{$(a[0]).oninput=lab;$(a[0]).onchange=sendCam;});
$('view').onchange=sendCam;$('awb').onchange=sendCam;
$('col').onchange=()=>{sel=+$('col').value;load();};
$('v').src='http://'+location.hostname+':81/stream';
setInterval(()=>fetch('/status').then(r=>r.json()).then(j=>{
  let b=-1,m=49;
  for(let i=0;i<3;i++)if(j.a[i]>m){m=j.a[i];b=i;}
  $('st').innerHTML='<b>Terdeteksi: '+(b<0?'-':NM[b])+'</b><br>'
   +NM.map((n,i)=>n+': area='+j.a[i]+' pusat=('+j.x[i]+','+j.y[i]+') box=['+j.b[i].join(',')+']').join('<br>')
   +'<br>tengah HSV=('+j.h+','+j.s+','+j.v+')';
}).catch(()=>{}),500);
load();[0,1,2].forEach(sendC);sendCam();
</script></body></html>)rawliteral";

static esp_err_t index_handler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, INDEX_HTML, HTTPD_RESP_USE_STRLEN);
}

static bool qget(const char *q, const char *key, int &out) {
  char buf[16];
  if (httpd_query_key_value(q, key, buf, sizeof(buf)) == ESP_OK) {
    out = atoi(buf);
    return true;
  }
  return false;
}

static esp_err_t set_handler(httpd_req_t *req) {
  char q[200];
  if (httpd_req_get_url_query_str(req, q, sizeof(q)) == ESP_OK) {
    int v, c;
    if (qget(q, "c", c) && c >= 0 && c < 3) {
      HsvRange r = g_rng[c];
      if (qget(q, "hmin", v)) r.h_min = constrain(v, 0, 179);
      if (qget(q, "hmax", v)) r.h_max = constrain(v, 0, 179);
      if (qget(q, "smin", v)) r.s_min = constrain(v, 0, 255);
      if (qget(q, "smax", v)) r.s_max = constrain(v, 0, 255);
      if (qget(q, "vmin", v)) r.v_min = constrain(v, 0, 255);
      if (qget(q, "vmax", v)) r.v_max = constrain(v, 0, 255);
      g_rng[c] = r;
    }
    if (qget(q, "view", v)) g_view = constrain(v, 0, 2);

    sensor_t *sen = esp_camera_sensor_get();
    if (qget(q, "aec", v))  sen->set_aec_value(sen, constrain(v, 0, 1200));
    if (qget(q, "gain", v)) sen->set_agc_gain(sen, constrain(v, 0, 30));
    if (qget(q, "awb", v)) {
      sen->set_whitebal(sen, v ? 1 : 0);
      sen->set_awb_gain(sen, v ? 1 : 0);
    }
  }
  httpd_resp_set_type(req, "text/plain");
  return httpd_resp_send(req, "ok", 2);
}

static esp_err_t status_handler(httpd_req_t *req) {
  char buf[400];
  snprintf(buf, sizeof(buf),
           "{\"a\":[%lu,%lu,%lu],\"x\":[%d,%d,%d],\"y\":[%d,%d,%d],"
           "\"b\":[[%d,%d,%d,%d],[%d,%d,%d,%d],[%d,%d,%d,%d]],\"h\":%d,\"s\":%d,\"v\":%d}",
           (unsigned long)g_area[0], (unsigned long)g_area[1], (unsigned long)g_area[2],
           g_cx[0], g_cx[1], g_cx[2], g_cy[0], g_cy[1], g_cy[2],
           g_bb[0][0], g_bb[0][1], g_bb[0][2], g_bb[0][3],
           g_bb[1][0], g_bb[1][1], g_bb[1][2], g_bb[1][3],
           g_bb[2][0], g_bb[2][1], g_bb[2][2], g_bb[2][3],
           g_ch, g_cs, g_cv);
  httpd_resp_set_type(req, "application/json");
  return httpd_resp_send(req, buf, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t stream_handler(httpd_req_t *req) {
  httpd_resp_set_type(req, "multipart/x-mixed-replace;boundary=frame");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

  while (true) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) { delay(10); continue; }

    const int W = fb->width, H = fb->height;
    uint16_t *px = (uint16_t *)fb->buf;
    const int view = g_view;
    HsvRange rg[3];
    for (int k = 0; k < 3; k++) rg[k] = g_rng[k];

    uint32_t cnt[3] = {0, 0, 0};
    memset(colc, 0, sizeof(colc));
    memset(rowc, 0, sizeof(rowc));
    uint64_t sx[3] = {0, 0, 0}, sy[3] = {0, 0, 0};
    int sr = 0, sg = 0, sb = 0, n = 0;

    for (int y = 0; y < H; y++) {
      for (int x = 0; x < W; x++) {
        int i = y * W + x;
        uint16_t p = sw(px[i]);
        int r = (p >> 11) & 0x1F, g = (p >> 5) & 0x3F, b = p & 0x1F;
        r = (r << 3) | (r >> 2);
        g = (g << 2) | (g >> 4);
        b = (b << 3) | (b >> 2);

        if (abs(x - W / 2) <= 2 && abs(y - H / 2) <= 2) { sr += r; sg += g; sb += b; n++; }

        uint8_t h, s, v;
        rgb_to_hsv_func(r, g, b, h, s, v);

        int hit = -1;
        for (int k = 0; k < 3; k++) {
          if (in_range(h, s, v, rg[k])) { hit = k; break; }
        }
        if (hit >= 0) {
          cnt[hit]++; sx[hit] += x; sy[hit] += y;
          colc[hit][x]++; rowc[hit][y]++;
        }

        if (view == 1)      { if (hit >= 0) px[i] = sw(COLOR565[hit]); }
        else if (view == 2) { px[i] = (hit >= 0) ? sw(COLOR565[hit]) : 0x0000; }
      }
    }

    uint8_t ch, cs, cv;
    rgb_to_hsv_func(sr / n, sg / n, sb / n, ch, cs, cv);
    g_ch = ch; g_cs = cs; g_cv = cv;
    for (int k = 0; k < 3; k++) {
      g_area[k] = cnt[k];
      g_cx[k] = cnt[k] ? (int)(sx[k] / cnt[k]) : -1;
      g_cy[k] = cnt[k] ? (int)(sy[k] / cnt[k]) : -1;
    }

    for (int k = 0; k < 3; k++) {
      int x0 = -1, x1 = -1, y0 = -1, y1 = -1;
      if (cnt[k] >= MIN_AREA_PX) {
        for (int x = 0; x < W; x++) if (colc[k][x] >= MIN_COL_ROW_PX) { if (x0 < 0) x0 = x; x1 = x; }
        for (int y = 0; y < H; y++) if (rowc[k][y] >= MIN_COL_ROW_PX) { if (y0 < 0) y0 = y; y1 = y; }
      }
      if (x0 >= 0 && y0 >= 0) {
        g_bb[k][0] = x0; g_bb[k][1] = y0; g_bb[k][2] = x1; g_bb[k][3] = y1;
        draw_rect(px, W, H, x0 - 1, y0 - 1, x1 + 1, y1 + 1, 0xFFFF);   
        draw_rect(px, W, H, x0, y0, x1, y1, sw(COLOR565[k]));          
        draw_label(px, W, H, x0, y0, y1, k);
      } else {
        g_bb[k][0] = g_bb[k][1] = g_bb[k][2] = g_bb[k][3] = -1;
      }
    }

    for (int i = 4; i <= 8; i++) {
      px[(H / 2) * W + (W / 2 + i)] = 0xFFFF;
      px[(H / 2) * W + (W / 2 - i)] = 0xFFFF;
      px[(H / 2 + i) * W + (W / 2)] = 0xFFFF;
      px[(H / 2 - i) * W + (W / 2)] = 0xFFFF;
    }

    uint8_t *jpg = NULL;
    size_t jlen = 0;
    bool ok = fmt2jpg(fb->buf, fb->len, W, H, PIXFORMAT_RGB565, 80, &jpg, &jlen);
    esp_camera_fb_return(fb);  
    if (!ok) { delay(10); continue; }

    char part[64];
    int plen = snprintf(part, sizeof(part),
                        "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", (unsigned)jlen);
    esp_err_t res = httpd_resp_send_chunk(req, "\r\n--frame\r\n", 10);
    if (res == ESP_OK) res = httpd_resp_send_chunk(req, part, plen);
    if (res == ESP_OK) res = httpd_resp_send_chunk(req, (const char *)jpg, jlen);
    free(jpg);
    if (res != ESP_OK) break;  
  }
  return ESP_OK;
}

void start_servers() {
  httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
  cfg.server_port = 80;
  cfg.stack_size = 8192;     

  httpd_uri_t u_index  = {"/", HTTP_GET, index_handler, NULL};
  httpd_uri_t u_set    = {"/set", HTTP_GET, set_handler, NULL};
  httpd_uri_t u_status = {"/status", HTTP_GET, status_handler, NULL};
  httpd_uri_t u_stream = {"/stream", HTTP_GET, stream_handler, NULL};

  httpd_handle_t ui = NULL;
  if (httpd_start(&ui, &cfg) == ESP_OK) {
    httpd_register_uri_handler(ui, &u_index);
    httpd_register_uri_handler(ui, &u_set);
    httpd_register_uri_handler(ui, &u_status);
  }

  cfg.server_port = 81;   
  cfg.ctrl_port += 1;
  httpd_handle_t st = NULL;
  if (httpd_start(&st, &cfg) == ESP_OK) {
    httpd_register_uri_handler(st, &u_stream);
  }
}
