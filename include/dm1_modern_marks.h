#ifndef FIRESTAFF_DM1_MODERN_MARKS_H
#define FIRESTAFF_DM1_MODERN_MARKS_H

/* Wall inscriptions and floor marks on top of a finished Modern view.
 *
 * ReDMCSB DUNVIEW.C F0107 writes readable text on the wall ahead and F0108
 * writes pressure plates and other floor marks. Both belong to a surface
 * that the Modern renderers draw anew, so they must be added again. Text
 * is cut into the surface below it. Marks take the light of the floor. */

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define DM1_MODERN_MARK_TEXT 0x80u
#define DM1_MODERN_MARK_FLOOR 0x40u
/* This pixel keeps its value. The soft edge of a mark stops here. */
#define DM1_MODERN_MARK_KEEP 0x20u
#define DM1_MODERN_MARK_COLOR 0x1fu

static inline float dm1_modern_mark_step(float low,float high,float x)
{
    x=(x-low)/(high-low);
    x=x<0.0f?0.0f:x>1.0f?1.0f:x;
    return x*x*(3.0f-2.0f*x);
}

/* The PC34 fittings bring a strip of bare wall that covers the joint of the
 * bricks above and below them (G0268 and on, and beside the fountain G0330).
 * Carved stone has its joints elsewhere, so the strip would show as a patch.
 * Mark three or more short gray rows below each other in the same columns.
 * Rows of five pixels need an even tone, since a hook has dark ones too.
 * White is the edge of a plate if a second edge or a keyhole lies near it in
 * the row. One or two rows are enough where they end at a row of twelve pixels
 * or more. Both pages hold 224 x 136 pixels, and art is RGBA. */
static inline void dm1_modern_joint_covers(const uint8_t *art,uint8_t *cover)
{
    enum { WIDTH=224, HEIGHT=136 };
    static uint8_t runs[HEIGHT][WIDTH];
    memset(cover,0,WIDTH*HEIGHT);
    memset(runs,0,sizeof(runs));
    for(int y=0;y<HEIGHT;y++)for(int x=0;x<WIDTH;){
        const uint8_t *row=art+y*WIDTH*4;
        int end=x,plain=1,white=0;
        unsigned least=255u,most=0u;
        for(;end<WIDTH && row[end*4+3];end++){
            const uint8_t *c=row+end*4;
            const unsigned high=c[0]>c[1]?(c[0]>c[2]?c[0]:c[2]):(c[1]>c[2]?c[1]:c[2]);
            const unsigned low=c[0]<c[1]?(c[0]<c[2]?c[0]:c[2]):(c[1]<c[2]?c[1]:c[2]);
            if(high<40u || high-low>high/5u)plain=0;
            white|=low>=225u;
            if(low<least)least=low;
            if(high>most)most=high;
        }
        for(int side=-1;white && plain && side<=1;side+=2){
            int at=side<0?x-1:end,size=0;
            for(int step=0;step<34 && at>=0 && at<WIDTH && !row[at*4+3];step++)at+=side;
            while(at>=0 && at<WIDTH && row[at*4+3]){at+=side;size++;}
            if(size && size<=6)plain=0;
        }
        if(plain && end-x>=3 && end-x<=(3u*least>=2u*most?5:4))runs[y][x]=(uint8_t)(end-x);
        x=end>x?end:x+1;
    }
    for(int y=0;y<HEIGHT;y++)for(int x=0;x<WIDTH;x++){
        const int width=runs[y][x];
        int last=y;
        if(!width || (y && runs[y-1][x]==width))continue;
        while(last+1<HEIGHT && runs[last+1][x]==width)last++;
        int wide=0;
        for(int side=0;side<2 && last-y<2;side++){
            const int beside=side?last+1:y-1;
            int from=x,to=x+width-1;
            if(beside<0 || beside>=HEIGHT)continue;
            const uint8_t *row=art+beside*WIDTH*4;
            if(!row[from*4+3] || !row[to*4+3])continue;
            while(from>0 && row[(from-1)*4+3])from--;
            while(to+1<WIDTH && row[(to+1)*4+3])to++;
            wide|=to-from>=11 && from<x-2 && to>x+width+1;
        }
        if(last-y>=2 || wide)for(int at=y;at<=last;at++)memset(cover+at*WIDTH+x,1,(size_t)width);
    }
}

/* The stone mask lets a joint of the painted wall show through one row. The
 * carved wall has its joints elsewhere, so close gaps of eight pixels or more
 * between gray rows. The row above the gap is the dark edge of the joint and
 * is painted over too. The changed pixels are marked in closed. */
static inline void dm1_modern_close_joint(uint8_t *art,uint8_t *closed)
{
    enum { WIDTH=224, HEIGHT=136 };
    memset(closed,0,WIDTH*HEIGHT);
    for(int y=1;y+1<HEIGHT;y++)for(int x=0,end;x<WIDTH;x=end+1){
        uint8_t *row=art+y*WIDTH*4;
        const uint8_t *above=row-WIDTH*4,*below=row+WIDTH*4;
        for(end=x;end<WIDTH && !row[end*4+3] && above[end*4+3] && below[end*4+3];end++){
            const uint8_t *a=above+end*4,*b=below+end*4;
            if(a[0]!=a[1] || a[1]!=a[2] || b[0]!=b[1] || b[1]!=b[2])break;
        }
        if(end-x<8)continue;
        for(int at=x;at<end;at++){
            uint8_t *edge=row+(at-WIDTH)*4;
            const uint8_t *top=y>1 && edge[3-WIDTH*4]?edge-WIDTH*4:edge;
            for(int c=0;c<3;c++){
                edge[c]=(uint8_t)((2*top[c]+below[at*4+c])/3);
                row[at*4+c]=(uint8_t)((top[c]+2*below[at*4+c])/3);
            }
            closed[y*WIDTH+at]=closed[(y-1)*WIDTH+at]=1;
        }
        /* The next row still has to see the gap. */
    }
    for(int i=0;i<WIDTH*HEIGHT;i++)if(closed[i])art[i*4+3]=255;
}

/* The small switch and the tiny switch (wall ornaments 7 and 14) are painted
 * with a piece of the wall around them, joint and all. On the carved stone that
 * piece shows as a pale patch that hides the switch. Keep only the switch: in
 * each row what lies between its dark edges, and where the joint runs through
 * the row, its darkest pixels. They become a dark hole with a knob of stone in
 * it. The art is RGBA. */
static inline void dm1_modern_free_switch(uint8_t *art,int width,int height)
{
    unsigned stone=0;
    for(int i=0;i<width*height;i++)
        if(art[i*4+3] && art[i*4]<224u && art[i*4]>stone)stone=art[i*4];
    for(int y=0;y<height;y++){
        uint8_t *row=art+y*width*4;
        int from=width,to=-1,first=width,last=-1;
        for(int x=0;x<width;x++)if(row[x*4+3]){
            if(row[x*4]*100u<=stone*65u){if(x<from)from=x;to=x;}
            if(row[x*4]*100u<=stone*45u){if(x<first)first=x;last=x;}
        }
        if(to-from>=9){from=first;to=last;}
        for(int x=0;x<width;x++){
            uint8_t *c=row+x*4;
            if(x<from || x>to)memset(c,0,4u);
            else if(c[3])c[0]=c[1]=c[2]=c[0]*100u<=stone*65u?30u:200u;
        }
    }
}

/* The stone plates (wall ornaments 22, 28, 49 and 54) have edges of white
 * dashes with gaps, which blend into the painted wall of the source. Against
 * the carved stone they look broken. Give each such line one tone, and drop
 * the cracks of the painted wall above the locks. The art is RGBA. */
static inline void dm1_modern_mend_plate(uint8_t *art,int width,int height,int global)
{
    if(global==7 || global==14){dm1_modern_free_switch(art,width,height);return;}
    if(global!=22 && global!=28 && global!=49 && global!=54)return;
    int left=width,right=-1;
    for(int i=0;i<width*height;i++)if(art[i*4+3]){
        if(i%width<left)left=i%width;
        if(i%width>right)right=i%width;
    }
    if(global==22 || global==28)for(int y=0;y<height;y++){
        uint8_t *row=art+y*width*4;
        int count=0;
        for(int x=left;x<=right;x++)count+=row[x*4+3]!=0;
        if(count*10<(right-left+1)*9){memset(row,0,(size_t)width*4u);continue;}
        /* The feet of the cracks stand in the upper edge itself. */
        for(int x=left+1;x<right;x++)if(row[x*4]>=224u)memcpy(row+x*4,row+x*4-4,4u);
        break;
    }
    for(int way=0;way<2;way++){
        const int lines=way?width:height,length=way?height:width;
        for(int line=0;line<lines;line++)for(int from=0;from<length;from++){
            unsigned sum=0,count=0,white=0;
            int end=from,gap=0;
            /* Upright lines further in belong to a keyhole. */
            if(way && line>left+2 && line<right-2)break;
            if(!art[(way?from*width+line:line*width+from)*4+3])continue;
            for(int at=from;at<length && gap<6;at++){
                const uint8_t *c=art+(way?at*width+line:line*width+at)*4;
                if(!c[3]){gap++;continue;}
                if(c[0]!=c[1] || c[1]!=c[2] || c[0]<48u)break;
                sum+=c[0];count++;white+=c[0]>=224u;gap=0;end=at+1;
            }
            if(end-from<8 || white*5u<(unsigned)(end-from)){
                if(end>from)from=end-1;
                continue;
            }
            for(int at=from;at<end;at++){
                uint8_t *c=art+(way?at*width+line:line*width+at)*4;
                c[0]=c[1]=c[2]=(uint8_t)(sum/count);c[3]=255u;
            }
            from=end-1;
        }
    }
}

/* Locks and slots of brass or bronze have their shine and shade painted on as
 * white, gray and pure red lines. Modern lights them itself, so give those
 * lines tones of the metal. Gray that is not at the edge stays: nails and the
 * keyhole. Returns 1 for such a plate. The art is RGBA. */
static inline int dm1_modern_plain_metal(uint8_t *art,int width,int height)
{
    unsigned brass=0,bronze=0,all=0,solid=0;
    uint8_t base[3];
    for(int i=0;i<width*height;i++)if(art[i*4+3]){
        const uint8_t *c=art+i*4;
        const int gray=c[0]<c[1]+24 && c[1]<c[0]+24 && c[1]<c[2]+24 && c[2]<c[1]+24;
        all+=!gray;solid++;
        brass+=c[0]>=200u && c[1]>=200u && c[2]<64u;
        bronze+=c[0]>=120u && c[0]<200u && c[1]*3u>=c[0] && c[1]*3u<=c[0]*2u && c[2]<64u;
    }
    if(!all || (brass+bronze)*2u<all)return 0;
    const int gold=brass>bronze;
    /* A button in a dark hole is no plate: the edge of its hole is stone. */
    const int plate=(brass+bronze)*20u>solid*7u;
    base[0]=gold?232u:146u;base[1]=gold?196u:73u;base[2]=gold?64u:10u;
    for(int y=0;y<height;y++)for(int x=0;x<width;x++){
        uint8_t *c=art+(y*width+x)*4;
        int edge=0;
        if(!c[3])continue;
        const int red=c[0]>=150u && c[1]<48u && c[2]<48u;
        const int gray=plate && c[0]==c[1] && c[1]==c[2] && c[0]>=64u;
        if(!red && !gray)continue;
        for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)
            edge|=x+i<0 || x+i>=width || y+j<0 || y+j>=height || !art[((y+j)*width+x+i)*4+3];
        if(red)for(int k=0;k<3;k++)c[k]=(uint8_t)(base[k]*(gold?6:7)/10u);
        else if(c[0]>=170u && (gold || edge))for(int k=0;k<3;k++)c[k]=(uint8_t)((base[k]*4u+255u)/5u);
        else if(edge)for(int k=0;k<3;k++)c[k]=(uint8_t)(base[k]*7u/10u);
    }
    return 1;
}

/* The locks of stone (wall ornaments 22 and 28) are a slab within a painted
 * frame of white and gray. The joint of the painted wall is its lower edge, and
 * it is missing on the carved wall. Mark the whole slab with one tone that the
 * shader turns into plain rock with a round edge, and keep the keyhole and what
 * is set in the stone. Call it after dm1_modern_mend_plate, which drops the
 * cracks above. The art is RGBA. */
static inline void dm1_modern_stone_lock(uint8_t *art,int width,int height)
{
    int left=width,right=-1,top=height,bottom=-1;
    for(int i=0;i<width*height;i++)if(art[i*4+3]){
        if(i%width<left)left=i%width;
        if(i%width>right)right=i%width;
        if(i/width<top)top=i/width;
        if(i/width>bottom)bottom=i/width;
    }
    if(right-left<12 || bottom-top<8)return;
    left++;right--;
    for(int y=0;y<height;y++)for(int x=0;x<width;x++){
        uint8_t *c=art+(y*width+x)*4;
        if(x<left || x>right || y<top || y>bottom){memset(c,0,4u);continue;}
        const int inside=x>left+2 && x<right-2 && y>top+2 && y<bottom-1;
        const int gray=c[0]==c[1] && c[1]==c[2];
        if(!inside || !c[3] || (gray && c[0]>=120u)){c[0]=180u;c[1]=170u;c[2]=158u;c[3]=255u;}
        else if(gray)c[0]=c[1]=c[2]=c[0]<48u?0u:40u;
    }
}

/* One lock is a plate of turquoise: cyan with patches of pure blue, in a frame
 * of white and gray lines. Keep the plate as a clean rectangle with the
 * keyhole, and the patches as a darker tone. The shader gives it an edge and
 * veins. Returns 1 for such a plate. The art is RGBA. */
static inline int dm1_modern_turquoise_plate(uint8_t *art,int width,int height)
{
    unsigned cyan=0,blue=0,solid=0,held=0,rows[256]={0},columns[256]={0};
    int top=height,bottom=-1,left=width,right=-1;
    if(width>256 || height>256)return 0;
    for(int y=0;y<height;y++)for(int x=0;x<width;x++){
        const uint8_t *c=art+(y*width+x)*4;
        if(!c[3])continue;
        solid++;
        if(c[2]<96u || c[0]*3u>c[2])continue;
        if(c[1]*4u>=c[2]*3u)cyan++;else blue++;
        rows[y]++;columns[x]++;
    }
    if(cyan<60u || !blue || (cyan+blue)*5u<solid*2u)return 0;
    for(int y=0;y<height;y++)if(rows[y]>=8u){if(top>y)top=y;bottom=y;}
    for(int x=0;x<width;x++)if(columns[x]*2u>=(unsigned)(bottom-top+1)){if(left>x)left=x;right=x;}
    for(int y=top;y<=bottom;y++)for(int x=left;x<=right;x++)held+=rows[y] && art[(y*width+x)*4+3]!=0;
    if(right-left<7 || bottom-top<4 || held*10u<(unsigned)((right-left+1)*(bottom-top+1))*9u ||
       (cyan+blue)*10u<held*7u)return 0;
    for(int y=0;y<height;y++)for(int x=0;x<width;x++){
        uint8_t *c=art+(y*width+x)*4;
        if(x<left || x>right || y<top || y>bottom){c[0]=c[1]=c[2]=c[3]=0u;continue;}
        const int edge=x==left || x==right || y==top || y==bottom;
        const int colored=c[2]>=96u && c[0]*3u<=c[2];
        if(!colored && !edge && c[3] && c[0]<170u){
            c[0]=c[1]=c[2]=8u;                   /* The keyhole. */
            continue;
        }
        const int dark=colored && !edge && c[1]*4u<c[2]*3u;
        c[0]=dark?10u:20u;c[1]=dark?138u:200u;c[2]=dark?158u:214u;c[3]=255u;
    }
    return 1;
}

/* The page holds 224 x 136 source pixels. The view starts at originX and
 * originY of the RGBA canvas and each source pixel covers scale squared.
 * Optional material IDs cover the view only. They keep meshes in front. */
static inline void dm1_modern_draw_marks(uint8_t *rgba,int canvasWidth,int originX,int originY,
    int scale,const uint8_t *page,const uint8_t palette[256][3],const uint16_t *ids)
{
    enum { WIDTH=224, HEIGHT=136 };
    float luma[32],most=1.0f;
    if(!rgba || !page || !palette || scale<1)return;
    for(int c=0;c<32;c++){
        luma[c]=0.2126f*palette[c][0]+0.7152f*palette[c][1]+0.0722f*palette[c][2];
        if(c>=16 && luma[c]>most)most=luma[c];
    }
    for(int sy=0;sy<HEIGHT;sy++)for(int sx=0;sx<WIDTH;sx++){
        int near=0;
        if(page[sy*WIDTH+sx]&DM1_MODERN_MARK_KEEP)continue;
        for(int j=-1;j<=1 && !near;j++)for(int i=-1;i<=1;i++)
            if(sx+i>=0 && sx+i<WIDTH && sy+j>=0 && sy+j<HEIGHT &&
               page[(sy+j)*WIDTH+sx+i]&(DM1_MODERN_MARK_TEXT|DM1_MODERN_MARK_FLOOR)){near=1;break;}
        if(!near)continue;
        for(int py=0;py<scale;py++)for(int px=0;px<scale;px++){
            if(ids){
                unsigned id=ids[((size_t)sy*scale+py)*WIDTH*scale+sx*scale+px];
                if(id!=0u && id!=1u)continue;
            }
            float x=(px+0.5f)/scale-0.5f,y=(py+0.5f)/scale-0.5f;
            int left=x<0.0f?-1:0,top=y<0.0f?-1:0;
            float fx=x-left,fy=y-top,dark=0.0f,light=0.0f,floor=0.0f,color[3]={0};
            for(int j=0;j<2;j++)for(int i=0;i<2;i++){
                int ax=sx+left+i,ay=sy+top+j;
                if(ax<0 || ay<0 || ax>=WIDTH || ay>=HEIGHT)continue;
                unsigned mark=page[ay*WIDTH+ax],c=mark&DM1_MODERN_MARK_COLOR;
                float w=(i?fx:1.0f-fx)*(j?fy:1.0f-fy);
                if(mark&DM1_MODERN_MARK_TEXT){
                    if(luma[c]>0.5f*most)light+=w;else dark+=w;
                }else if(mark&DM1_MODERN_MARK_FLOOR){
                    floor+=w;
                    for(int k=0;k<3;k++)color[k]+=w*palette[c][k];
                }
            }
            uint8_t *out=rgba+(((size_t)(originY+sy*scale+py))*canvasWidth+originX+sx*scale+px)*4u;
            if(floor>0.0f){
                float level=(0.2126f*out[0]+0.7152f*out[1]+0.0722f*out[2])/80.0f;
                float cover=0.72f*dm1_modern_mark_step(0.25f,0.75f,floor);
                level=level<0.18f?0.18f:level>1.3f?1.3f:level;
                for(int k=0;k<3;k++){
                    float v=out[k]*(1.0f-cover)+cover*level*color[k]/floor;
                    out[k]=(uint8_t)(v>255.0f?255.0f:v);
                }
            }
            if(dark>0.0f || light>0.0f){
                float cut=1.0f-0.86f*dm1_modern_mark_step(0.15f,0.75f,dark);
                float edge=0.55f*dm1_modern_mark_step(0.2f,0.9f,light);
                for(int k=0;k<3;k++){
                    float v=out[k]*cut;
                    v+=edge*(1.6f*v+26.0f-v);
                    out[k]=(uint8_t)(v>255.0f?255.0f:v);
                }
            }
        }
    }
}

#endif
