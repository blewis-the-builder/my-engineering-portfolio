function dq = suspensionEOM(t,q,params)


%% States

x = q(1);
dx = q(2);

yd = q(3);
dyd = q(4);

theta = q(5);
dtheta = q(6);



%% Parameters

mA = params.mA;
mC = params.mC;

rW = params.rW;

Ln = params.Ln;
k = params.k;

hc = params.h_c;
Lc = params.L_c;

g = params.g;

Izz = params.Izz_A;



%% External Force

% 1/4 scale push force

Fc = 0.02405;



%% Suspension geometry

% horizontal distance from wheel center to spring mount
a = params.a;

%% Wheel vertical input (bump)

bump_height = 0.01;   % 10 mm bump
bump_time = 0.5;      % seconds

yw = rW;

%% Spring geometry

b = yd - yw - hc/2;


% Default: no spring force if spring is horizontal or inverted
Fy_spring = 0;


if b > 0

    % spring length
    L = sqrt(a^2+b^2);

    % spring compression
    Ls = Ln - L;

    % spring only pushes
    Fs = max(k*Ls,0);

    % vertical component of spring force
    Fy_spring = 2*Fs*(b/L);

end

%% Hard stop force

y_min = yw + hc/2;

if yd < y_min

    k_stop = 5000;  % very stiff contact

    Fy_stop = k_stop*(y_min-yd);

else

    Fy_stop = 0;

end


%% Vertical chassis motion

ydd = (Fy_spring + Fy_stop - mC*g)/mC;


%% Horizontal motion


% Fc = mC*xdd

xdd = Fc/mC;



%% Rolling constraint

% xdd+rW*thetadd=0

thetadd = -xdd/rW;



%% State derivative vector

dq = [

dx;
xdd;

dyd;
ydd;

dtheta;
thetadd

];


end