SPRING-ASSISTED ACTIVE SUSPENSION PORTFOLIO UPDATE
================================================

1. Extract this ZIP. Copy the Images, Videos, and Documents folders into
   the root of your existing PORTFOLIO repository (merge the folders;
   do not delete the other project folders).
2. Open spring-assisted-suspension-project-block.html in VS Code.
   Copy all of its contents into index.html, replacing the existing
   <!-- 02: SPRING-ASSISTED ACTIVE SUSPENSION --> project block, ending
   immediately before the next project. Do not replace all of index.html.
3. Use your existing .brain-photo-grid class for the responsive 2-column
   galleries. If it is missing, add the following in your existing CSS:
   .brain-photo-grid {
     display:grid;
     grid-template-columns:repeat(2,minmax(0,1fr));
     gap:1.5rem;
     margin:1.5rem 0;
   }
   @media(max-width:600px) {
     .brain-photo-grid { grid-template-columns:1fr; }
   }
4. Preview locally. Commit and push your changes when ready.
5. The Canva presentation is included as a web-optimized MP4 and is embedded
   within Final Design. Its original diagrams and plots are also included.

The original supplied MATLAB and MotionGenesis source code is preserved.
The charts, CSV and model animation were reconstructed with Python/SciPy
from the actual MATLAB equations (not exported from MATLAB). The
animation is slowed for viewing and uses flat ground to match the solver.
The physical test videos have been converted to web-friendly MP4s and
their audio removed. The six photographs are unchanged apart from names.
The original presentation contains simulated results and physical test footage,
but no quantified experimental chassis-height time series. Numerical results
are labeled as simulation, not experiment.
The existing project title is preserved, but the supplied materials do not
document a powered closed-loop active suspension controller.
