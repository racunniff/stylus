typedef struct {
    int
	vp_opened,			/* Is this viewport used?	*/
	vp_cmode;
    Driver
	vp_gdev;
    int16
	dev_x1, dev_y1,			/* The physical bounds		*/
	dev_x2, dev_y2,
	vp_cres;
    float
	vp_x1, vp_y1,			/* The virtual bounds		*/
	vp_x2, vp_y2,
	vp_xoff, vp_yoff,		/* Offsets, for tiling		*/
	dev_xdiff,
	dev_ydiff,
	vp_xdiff,
	vp_ydiff;
    void
	*vp_clippath;			/* Path for default cliptopath */
    int
	vp_cliplen;			/* Length of clip path */
} ViewPort;

extern ViewPort
    *_VP_List;
extern float
    _clip_l, _clip_r,
    _clip_t, _clip_b;


/* Macros for efficient processing */
#define GTOV( vpp, sx, sy, dx, dy )	(\
    dx = vpp->vp_x1+(vpp->vp_xdiff*(sx-vpp->dev_x1))/vpp->dev_xdiff-vpp->vp_xoff,\
    dy = vpp->vp_y1+(vpp->vp_ydiff*(sy-vpp->dev_y1))/vpp->dev_ydiff-vpp->vp_yoff\
)

#define VTOG( vpp, sx, sy, dx, dy )	(\
    dx = vpp->dev_x1+FTOI(vpp->dev_xoff+vpp->dev_xdiff*FDIV(sx-vpp->vp_x1,vpp->vp_xdiff)),\
    dy = vpp->dev_y1+FTOI(vpp->def_yoff+vpp->dev_ydiff*FDIV(sy-vpp->vp_y1,vpp->vp_ydiff))\
)

/*** EOF vp_list.h ***/
