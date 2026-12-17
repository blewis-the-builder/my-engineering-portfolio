function animate_suspension(t,q,params,FPS)


%% Parameters

rW = params.rW;

hc = params.h_c;

Lc = params.L_c;

% Spring attachment distance

a = params.a;

%% Bump input

bump_height = 0.01;
bump_time = 0.5;

%% States

x = q(:,1);

yd = q(:,3);

theta = q(:,5);

%% Interpolation

t_anim = t(1):1/FPS:t(end);


x_anim = interp1(t,x,t_anim);

yd_anim = interp1(t,yd,t_anim);

theta_anim = interp1(t,theta,t_anim);


%% Wheel

alpha = linspace(0,2*pi,50);


wheel_x = rW*cos(alpha);

wheel_y = rW*sin(alpha);

%% Chassis

chassis_x = [-Lc/2 Lc/2 Lc/2 -Lc/2];

chassis_y = [hc/2 hc/2 -hc/2 -hc/2];

%% Animation

figure

set(gcf,'color','w')        % figure background
set(gca,'Color','w')        % axes background
set(gca,'XColor','k')       % x-axis numbers/ticks
set(gca,'YColor','k')       % y-axis numbers/ticks
for i = 1:length(t_anim)


clf
hold on
axis equal

% Axis colors
set(gca,'Color','w')
set(gca,'XColor','k')
set(gca,'YColor','k')



    %% Current position


    xc = x_anim(i);


    % chassis center

    yc = yd_anim(i);



    %% Wheel rotation


    th = theta_anim(i);


    R = [

        cos(th) -sin(th);

        sin(th) cos(th)

        ];



    wheel = R*[wheel_x;wheel_y];


    wheel(1,:) = wheel(1,:) + xc;

%% Wheel vertical position

if t_anim(i) < bump_time
    yw = rW + bump_height*sin(pi*t_anim(i)/bump_time);
else
    yw = rW;
end


wheel(2,:) = wheel(2,:) + yw;

fill(wheel(1,:),wheel(2,:),[0.3 0.3 0.3])

    %% Chassis


    chassis = [

        chassis_x;

        chassis_y

        ];


    chassis(1,:) = chassis(1,:) + xc;

    chassis(2,:) = chassis(2,:) + yc;



    fill(chassis(1,:),chassis(2,:),[0 0.4 1])



%% Spring attachment points

% wheel center
wheel_attach = [
    xc;
    yw
];

% chassis spring attachment height
spring_y = yc - hc/2;

% do not allow spring attachment below wheel center
spring_y = max(spring_y,yw);

% right chassis attachment
right_attach = [
    xc+a;
    spring_y
];


% left chassis attachment
left_attach = [
    xc-a;
    spring_y
];


    %% Draw springs


    drawSpring(wheel_attach,right_attach)

    drawSpring(wheel_attach,left_attach)



    %% Ground


    plot([xc-1 xc+1],[0 0],'k','LineWidth',2)



    %% Limits


axis([xc-0.15 xc+0.15 -0.05 0.25])


    xlabel("x (m)")
    ylabel("y (m)")


    title(sprintf("Time = %.2f s",t_anim(i)))


    drawnow
    pause(0.016)

end


end




%% Spring drawing function

function drawSpring(p1,p2)


nCoils = 8;


radius = 0.004;



% spring vector

v = p2-p1;


L = norm(v);



if L < 1e-6

    return

end



% direction

e = v/L;


% perpendicular

n = [-e(2);e(1)];

% Keep spring coils consistently oriented
if n(2) < 0
    n = -n;
end



% coil points

s = linspace(0,L,200);



spring_x = zeros(size(s));

spring_y = zeros(size(s));



for j = 1:length(s)


    offset = radius*sin(2*pi*nCoils*s(j)/L);


    point = p1 + e*s(j)+n*offset;


    spring_x(j)=point(1);

    spring_y(j)=point(2);


end



plot(spring_x,spring_y,'k','LineWidth',2)


end


