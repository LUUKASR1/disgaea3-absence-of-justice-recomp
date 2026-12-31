/* Tests only: D3_PISCA=folder watches every frame shown, without holding the game, and saves the places that change and go back to exactly
 * what they were within a few frames (before | during | after, side by side). Included into graphics.cpp. */
struct FlickerProbe{
    static constexpr UINT N=16,K=7;std::string dir;Ref<ID3D12Resource> rb[N];const uint8_t* map[N]{};UINT64 at[N]{};Ref<ID3D12Fence> fence;UINT64 value=0;UINT w=0,h=0,pitch=0;
    struct Info{float t;unsigned pass,draws;}info[N]{};std::atomic<UINT64> sent{0},done{0};std::atomic<unsigned> lost{0};
    struct Tile{uint64_t hash;int c[3];};std::vector<Tile> tiles[K+1];std::vector<uint8_t> pix[K+1];Info past[K+1]{};UINT64 seen=0;unsigned saved=0;UINT rx=0,ry=0,rw=0,rh=0;unsigned rec=0;std::FILE* raw=nullptr;std::map<unsigned,unsigned> where;
    void event(UINT64 f,unsigned k,UINT x0,UINT y0,UINT x1,UINT y1,unsigned count){
        const unsigned place=(x0/64)<<8|(y0/64);++where[place];const auto& i=past[(f-k)%(K+1)];
        std::fprintf(stderr,"[pisca] quadro=%llu dura=%u blocos=%u area=%u,%u,%u,%u pass=%u t=%.3f draws=%u/%u/%u\n",f-k,k,count,x0,y0,x1,y1,i.pass,i.t,past[(f-k-1)%(K+1)].draws,i.draws,past[f%(K+1)].draws);
        if(saved>=80||where[place]>4)return;
        ++saved;
        x0=x0>24?x0-24:0;y0=y0>24?y0-24:0;x1=std::min(w,x1+24);y1=std::min(h,y1+24);const UINT cw=x1-x0,ch=y1-y0;std::vector<uint8_t> o(static_cast<size_t>(cw)*3*ch*4,255);
        const UINT64 q[3]={f-k-1,f-k,f};for(UINT n=0;n<3;++n)for(UINT y=0;y<ch;++y){const uint8_t* s=&pix[q[n]%(K+1)][(static_cast<size_t>(y0+y)*w+x0)*4];uint8_t* d=&o[(static_cast<size_t>(y)*cw*3+n*cw)*4];for(UINT x=0;x<cw;++x){d[x*4]=s[x*4];d[x*4+1]=s[x*4+1];d[x*4+2]=s[x*4+2];}}
        char name[64];std::snprintf(name,sizeof name,"/%03u_q%llu_d%u.png",saved,f-k,k);stbi_write_png((dir+name).c_str(),(int)cw*3,(int)ch,4,o.data(),(int)cw*12);
    }
    void look(UINT s){
        const UINT64 f=seen++;const UINT c=f%(K+1);past[c]=info[s];auto& p=pix[c];p.resize(static_cast<size_t>(w)*h*4);for(UINT y=0;y<h;++y)std::memcpy(&p[static_cast<size_t>(y)*w*4],map[s]+static_cast<size_t>(pitch)*y,static_cast<size_t>(w)*4);
        /* a file called grava with "x y w h frames" writes that window of the next frames, in order, to grava.raw */
        if(!rec){std::FILE* g=std::fopen((dir+"/grava").c_str(),"r");if(g){if(std::fscanf(g,"%u %u %u %u %u",&rx,&ry,&rw,&rh,&rec)!=5||rx+rw>w||ry+rh>h)rec=0;std::fclose(g);std::remove((dir+"/grava").c_str());if(rec)raw=std::fopen((dir+"/grava.raw").c_str(),"wb");}}
        if(rec&&raw){if(rec>0){for(UINT y=0;y<rh;++y)std::fwrite(&p[(static_cast<size_t>(ry+y)*w+rx)*4],4,rw,raw);std::fprintf(stderr,"[grava] quadro=%llu pass=%u t=%.3f draws=%u\n",f,past[c].pass,past[c].t,past[c].draws);}if(!--rec){std::fclose(raw);raw=nullptr;}}
        const UINT tw=w/8,th=h/8;auto& T=tiles[c];T.resize(static_cast<size_t>(tw)*th);
        for(UINT ty=0;ty<th;++ty)for(UINT tx=0;tx<tw;++tx){Tile t{1469598103934665603ull,{0,0,0}};for(UINT y=0;y<8;++y){const uint8_t* r=&p[(static_cast<size_t>(ty*8+y)*w+tx*8)*4];for(int i=0;i<4;++i){uint64_t v;std::memcpy(&v,r+i*8,8);t.hash=(t.hash^(v&0x00ffffff00ffffffull))*1099511628211ull;t.hash^=t.hash>>29;}for(int x=0;x<8;x+=2)for(int i=0;i<3;++i)t.c[i]+=r[x*4+i];}T[static_cast<size_t>(ty)*tw+tx]=t;}
        if(f<=K)return;
        for(unsigned k=1;k<K;++k){const auto& B=tiles[(f-k-1)%(K+1)];const auto& M=tiles[(f-k)%(K+1)];const auto& L=tiles[(f-1)%(K+1)];UINT x0=w,y0=h,x1=0,y1=0;unsigned count=0;
            for(UINT ty=0;ty<th;++ty)for(UINT tx=0;tx<tw;++tx){const size_t i=static_cast<size_t>(ty)*tw+tx;if(T[i].hash!=B[i].hash||M[i].hash==T[i].hash||L[i].hash==T[i].hash)continue;
                int d=0;for(int j=0;j<3;++j)d=std::max(d,std::abs(M[i].c[j]-B[i].c[j]));if(d<32*12)continue;++count;x0=std::min(x0,tx*8);y0=std::min(y0,ty*8);x1=std::max(x1,tx*8+8);y1=std::max(y1,ty*8+8);}
            if(count>=3)event(f,k,x0,y0,x1,y1,count);}
    }
    void run(){HANDLE e=CreateEventW(nullptr,FALSE,FALSE,nullptr);for(;;){const UINT64 d=done.load();if(d==sent.load()){Sleep(1);continue;}const UINT s=d%N;if(fence->GetCompletedValue()<at[s]){fence->SetEventOnCompletion(at[s],e);WaitForSingleObject(e,2000);}look(s);done.store(d+1);
        if(seen%5400==0)std::fprintf(stderr,"[pisca] vistos=%llu perdidos=%u\n",seen,lost.load());}}
    /* output is in COPY_DEST; it is left there */
    bool copy(ID3D12Resource* output){
        const auto desc=output->GetDesc();if(desc.Format==DXGI_FORMAT_R16G16B16A16_FLOAT)return false;
        if(!fence.p){D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp{};UINT64 total=0;gpu->device->GetCopyableFootprints(&desc,0,1,0,&fp,nullptr,nullptr,&total);w=(UINT)desc.Width;h=desc.Height;pitch=fp.Footprint.RowPitch;
            checked(gpu->device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_ID3D12Fence,reinterpret_cast<void**>(fence.put())),"Probe fence");
            for(UINT i=0;i<N;++i){D3D12_HEAP_PROPERTIES hp{};hp.Type=D3D12_HEAP_TYPE_READBACK;D3D12_RESOURCE_DESC bd{};bd.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;bd.Width=total;bd.Height=1;bd.DepthOrArraySize=1;bd.MipLevels=1;bd.SampleDesc.Count=1;bd.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
                checked(gpu->device->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&bd,D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_ID3D12Resource,reinterpret_cast<void**>(rb[i].put())),"Probe buffer");void* m=nullptr;rb[i]->Map(0,nullptr,&m);map[i]=static_cast<const uint8_t*>(m);}
            std::thread([this]{run();}).detach();}
        if(desc.Width!=w||desc.Height!=h)return false;
        if(sent.load()-done.load()>=N-1){lost.fetch_add(1);return false;}
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp{};gpu->device->GetCopyableFootprints(&desc,0,1,0,&fp,nullptr,nullptr,nullptr);
        transition(output,D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_COPY_SOURCE);
        D3D12_TEXTURE_COPY_LOCATION src{},dst{};src.pResource=output;src.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;dst.pResource=rb[sent.load()%N].p;dst.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;dst.PlacedFootprint=fp;
        gpu->commands->CopyTextureRegion(&dst,0,0,0,&src,nullptr);transition(output,D3D12_RESOURCE_STATE_COPY_SOURCE,D3D12_RESOURCE_STATE_COPY_DEST);return true;
    }
    void sent_now(){const UINT s=sent.load()%N;info[s]={d3_probe_t,d3_probe_pass,d3_probe_draws};gpu->queue->Signal(fence.p,++value);at[s]=value;sent.fetch_add(1);}
};
