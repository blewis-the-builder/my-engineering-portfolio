clear
close all
clc


%% Parameters

params = suspensionParams();


%% Initial Conditions

x0 = 0;
dx0 = 0;

%yd0 = 0.1048;
yd0 = 0.035*sind(47) + params.rW + params.h_c/2;
dyd0 = 0;

theta0 = 0;
dtheta0 = 0;


q0 = [
    x0;
    dx0;
    yd0;
    dyd0;
    theta0;
    dtheta0
];


% Simulation

tspan = [0 2];

[t,q] = ode45(@(t,q)suspensionEOM(t,q,params), tspan, q0);


%% Compute accelerations

xdd = zeros(length(t),1);
ydd = zeros(length(t),1);

for i = 1:length(t)

    dq = suspensionEOM(t(i),q(i,:)',params);

    xdd(i) = dq(2);    % x''
    ydd(i) = dq(4);    % y''

end


%% Plot Results

figure

% Vertical displacement
subplot(4,1,1)
plot(t,q(:,3),'LineWidth',1.5)
grid on
xlabel('Time (s)')
ylabel('y_d (m)')
title('Vertical Displacement')


% Vertical acceleration
subplot(4,1,2)
plot(t,ydd,'LineWidth',1.5)
grid on
xlabel('Time (s)')
ylabel('y_d'''' (m/s^2)')
title('Vertical Acceleration')


% Horizontal velocity
subplot(4,1,3)
plot(t,q(:,2),'LineWidth',1.5)
grid on
xlabel('Time (s)')
ylabel('x'' (m/s)')
title('Horizontal Velocity')


% Horizontal acceleration
subplot(4,1,4)
plot(t,xdd,'LineWidth',1.5)
grid on
xlabel('Time (s)')
ylabel('x'''' (m/s^2)')
title('Horizontal Acceleration')

% --- SET SPEED AND RUN ANIMATION ---
FPS = 60; 

animate_suspension(t,q,params,FPS)
