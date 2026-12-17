"""Reconstruct the supplied suspensionMain.m / suspensionEOM.m model in Python.
Run with Python, NumPy, SciPy, Matplotlib and ffmpeg installed.
Outputs: CSV and plots + a flat-ground animation, not original MATLAB exports.
The 10 mm bump in animate_suspension.m is deliberately not drawn: the EOM
uses a constant wheel-center height and does not apply that bump dynamically.
"""
from pathlib import Path
import numpy as np
from scipy.integrate import solve_ivp
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation, FFMpegWriter
from matplotlib.patches import Polygon, Circle
from matplotlib.ticker import MaxNLocator
root=Path(__file__).resolve().parents[2]
figdir=root/"Images"/"Spring Assisted Suspension"
viddir=root/"Videos"/"Spring Assisted Suspension"
docdir=Path(__file__).resolve().parent
for p in (figdir,viddir): p.mkdir(parents=True,exist_ok=True)
mC=0.322; rW=0.022575; Ln=0.035; hc=0.123825; Lc=0.1651
a=0.0239; k=293.44; g=9.81; Fc=0.02405; kstop=5000
ymin=rW+hc/2
y0=Ln*np.sin(np.deg2rad(47))+ymin
def eom(t,q):
    x,dx,y,dy,theta,dtheta=q
    b=y-ymin
    L=np.hypot(a,b)
    fs=2*max(k*(Ln-L),0)*b/L if b>0 else 0
    stop=kstop*max(ymin-y,0)
    ax=Fc/mC
    ay=(fs+stop-mC*g)/mC
    return np.array([dx,ax,dy,ay,dtheta,-ax/rW])
t=np.linspace(0,2,4001)
q0=[0,0,y0,0,0,0]
sol=solve_ivp(eom,(0,2),q0,t_eval=t,rtol=1e-9,atol=1e-11,max_step=.001)
assert sol.success
x,dx,y,dy,theta,dtheta=sol.y
ax,ay=np.array([eom(tt,qq) for tt,qq in zip(t,sol.y.T)])[:,[1,3]].T
delta=(y-y0)*1000
i=int(np.argmin(delta))
print(f"y0={y0:.9f} m; ymin={y[i]:.9f} m; min_delta={delta[i]:.6f} mm at {t[i]:.4f} s; max_delta={delta.max():.6f} mm; final_delta={delta[-1]:.6f} mm; final_x={x[-1]*1000:.6f} mm; max_dx={dx[-1]:.6f} m/s; ax={ax[0]:.6f} m/s²")
np.savetxt(docdir/"Reconstructed_Model_Results.csv",np.column_stack((t,x,dx,ax,y,delta,dy,ay,theta,dtheta)),delimiter=",",header="time_s,x_m,vx_m_s,ax_m_s2,chassis_center_y_m,change_in_height_mm,vy_m_s,ay_m_s2,wheel_angle_rad,wheel_angular_velocity_rad_s",comments="",fmt="%.10g")
plt.rcParams.update({"font.family":"DejaVu Sans","font.size":12,"axes.titlesize":15,"axes.labelsize":12,"axes.spines.top":False,"axes.spines.right":False,"axes.edgecolor":"#AFA7AA","text.color":"#29232A","axes.labelcolor":"#29232A","xtick.color":"#51464A","ytick.color":"#51464A","savefig.facecolor":"white"})
wine="#782F40"; gold="#AA7F27"; ink="#29232A"
def clean(ax):
    ax.grid(alpha=.25,color="#9B8D94")
    ax.set_xlim(0,2)
    ax.xaxis.set_major_locator(MaxNLocator(6))
fig,axp=plt.subplots(figsize=(10,4.7),layout="constrained")
axp.plot(t,delta,color=wine,lw=2,label="Chassis center height change")
axp.axhline(0,color="#777075",lw=1,ls="--")
axp.scatter(t[i],delta[i],s=45,color=gold,zorder=5)
axp.annotate(f"Maximum downward change: {abs(delta[i]):.2f} mm",xy=(t[i],delta[i]),xytext=(.43,-8.0),arrowprops=dict(arrowstyle="->",color=gold),color=ink,fontsize=12,bbox=dict(fc="white",ec="none",alpha=.9,pad=2))
axp.set(title="Predicted change in chassis height",xlabel="Time (s)",ylabel="Change from initial height (mm)")
clean(axp)
fig.savefig(figdir/"Chassis_Height_Plot.png",dpi=160); plt.close(fig)
fig,axs=plt.subplots(2,2,figsize=(11,6.3),layout="constrained")
for p,series,title,label in zip(axs.ravel(),[y*1000,ay,dx,ax],["Chassis center height","Vertical acceleration","Horizontal velocity","Horizontal acceleration"],["Height (mm)","Acceleration (m/s²)","Velocity (m/s)","Acceleration (m/s²)"]):
    p.plot(t,series,color=wine,lw=1.6); p.set(title=title,xlabel="Time (s)",ylabel=label); clean(p)
axs[1,1].set_ylim(0,.1)
fig.savefig(figdir/"Dynamics_Plots.png",dpi=150); plt.close(fig)
# Diagram with the same chassis dimensions as supplied animation, flat ground.
fig,(left,right)=plt.subplots(1,2,figsize=(10,4.8),gridspec_kw={"width_ratios":[1.2,1]},layout="constrained")
left.set_aspect("equal")
left.set(xlim=(-.10,.25),ylim=(-.015,.21),xlabel="Horizontal position (m)",ylabel="Vertical position (m)",title="Wheel and sprung chassis")
left.axhline(0,color=ink,lw=2)
left.grid(alpha=.18)
rect=Polygon(np.zeros((4,2)),closed=True,fc="#D5BA83",ec=wine,lw=2,alpha=.85)
wheel=Circle((0,rW),rW,fc="#4F4549",ec="#29232A",lw=1.5)
left.add_patch(rect);left.add_patch(wheel)
spoke,=left.plot([],[],color="white",lw=2)
springs=[left.plot([],[],color=wine,lw=1.6)[0] for _ in range(2)]
right.plot(t,delta,color="#BFB5B9",lw=1.3)
trace,=right.plot([],[],color=wine,lw=2)
point,=right.plot([],[],"o",color=gold,ms=5)
right.set(title="Chassis height change",xlabel="Time (s)",ylabel="Change (mm)")
clean(right)
caption=fig.suptitle("Reconstruction of MATLAB model • flat ground",fontsize=16,fontweight="bold")
time_label=left.text(.03,.96,"",transform=left.transAxes,va="top",ha="left",fontsize=10,bbox=dict(fc="white",ec="none",alpha=.85))
def coil(p1,p2):
    v=p2-p1; length=np.linalg.norm(v); u=v/length; n=np.array([-u[1],u[0]])
    s=np.linspace(0,1,120)
    return (p1[:,None]+v[:,None]*s+0.003*n[:,None]*np.sin(2*np.pi*8*s)).T
def update(j):
    idx=min(j*40,len(t)-1)
    xc,yc,th=x[idx],y[idx],theta[idx]
    rect.set_xy(np.array([[xc-Lc/2,yc-hc/2],[xc+Lc/2,yc-hc/2],[xc+Lc/2,yc+hc/2],[xc-Lc/2,yc+hc/2]]))
    wheel.center=(xc,rW)
    spoke.set_data([xc,xc+rW*.84*np.cos(th)],[rW,rW+rW*.84*np.sin(th)])
    for sign,line in zip([-1,1],springs):
        coords=coil(np.array([xc,rW]),np.array([xc+sign*a,max(yc-hc/2,rW)]))
        line.set_data(coords[:,0],coords[:,1])
    trace.set_data(t[:idx+1],delta[:idx+1]); point.set_data([t[idx]],[delta[idx]])
    time_label.set_text(f"t = {t[idx]:.2f} s\nΔh = {delta[idx]:+.1f} mm")
    return rect,wheel,spoke,*springs,trace,point,time_label
ani=FuncAnimation(fig,update,frames=101,interval=1000/25,blit=False)
ani.save(viddir/"Model_Animation.mp4",writer=FFMpegWriter(fps=25,codec="libx264",extra_args=["-pix_fmt","yuv420p","-movflags","+faststart"]),dpi=110)
plt.close(fig)
