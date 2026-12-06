/** PM2 kullanacaksan: pm2 start ecosystem.config.cjs */
module.exports = {
  apps: [
    {
      name: 'c4-guard',
      script: 'src/server.js',
      cwd: __dirname,
      instances: 1,
      autorestart: true,
      watch: false,
      env: {
        GUARD_PORT: 4789,
        GUARD_HOST: '127.0.0.1',
        GUARD_ADMIN_TOKEN: 'CHANGE_ME',
      },
    },
  ],
};